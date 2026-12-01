#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// Persistent record of how computer links start and end, for diagnosing
// computers that stop reconnecting. It survives reboots because opening the
// serial port resets the board.
struct ConnectionLog {
  enum Kind : uint8_t { Connected=1, Secured=2, Disconnected=3, Dropped=4 };
  // Why the switcher itself ended a link (Dropped entries).
  enum Cause : uint8_t { None=0, ForgottenIdentity, Forgetting, NoFreePeer, NewComputerSlotOccupied,
    NotEncrypted, PairingSlotOccupied, SaveFailed, DuplicateSlot, EventOverflow, StalledLink,
    StalledSends, ForgetComputer, TestDrop };
  struct Entry { uint32_t boot=0, ms=0; uint8_t kind=0, slot=0xff, code=0; int8_t rssi=0; uint8_t address[6]={}; uint16_t padding=0; };
  static constexpr unsigned Capacity=32;
  uint32_t version=1, boot=0, next=0, count=0;
  Entry entries[Capacity];

  // slot 0xff = unknown; code = HCI reason (Disconnected) or Cause (Dropped).
  // rssi: the switcher's last reading of this computer's signal (0 = unknown).
  void add(uint8_t kind,uint8_t slot,uint8_t code,const uint8_t *address,uint32_t ms,int8_t rssi=0){
    Entry &e=entries[next];e={};e.boot=boot;e.ms=ms;e.kind=kind;e.slot=slot;e.code=code;e.rssi=rssi;
    if(address)memcpy(e.address,address,6);
    next=(next+1)%Capacity;if(count<Capacity)++count;
  }
  template<class F> void each(F f) const {
    for(uint32_t i=0;i<count;++i)f(entries[(next+Capacity-count+i)%Capacity]);
  }
  bool load(const void *bytes,size_t size){
    if(size!=sizeof(ConnectionLog))return false;
    ConnectionLog loaded;memcpy(&loaded,bytes,size);
    if(loaded.version!=1||loaded.next>=Capacity||loaded.count>Capacity)return false;
    *this=loaded;return true;
  }
};

inline const char *connectionKindName(uint8_t kind){
  switch(kind){
    case ConnectionLog::Connected:return "connected";
    case ConnectionLog::Secured:return "secured";
    case ConnectionLog::Disconnected:return "disconnected";
    case ConnectionLog::Dropped:return "dropped by switcher";
    default:return "unknown";
  }
}
inline const char *connectionCauseName(uint8_t cause){
  static const char *names[]={"none","forgotten computer","forget in progress","no free connection",
    "new computer, selected slot occupied","not encrypted or bonded","pairing slot occupied",
    "pairing save failed","duplicate slot","event overflow","stalled link","stalled sends","forget computer","test drop"};
  return cause<sizeof(names)/sizeof(names[0])?names[cause]:"unknown";
}
