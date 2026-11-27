#include "ConnectionLog.h"
#include <cassert>
#include <cstring>
int main(){
  ConnectionLog log;log.boot=3;
  const uint8_t address[6]={1,2,3,4,5,6};
  for(uint32_t i=0;i<40;++i)log.add(ConnectionLog::Disconnected,1,uint8_t(i),address,1000+i);
  assert(log.count==ConnectionLog::Capacity);
  uint32_t first=0,seen=0;log.each([&](const ConnectionLog::Entry &e){if(!seen)first=e.code;++seen;assert(e.boot==3&&e.slot==1&&!memcmp(e.address,address,6));});
  assert(seen==ConnectionLog::Capacity&&first==8); // oldest kept entry first
  ConnectionLog restored;assert(restored.load(&log,sizeof(log))&&restored.count==log.count&&restored.next==log.next);
  assert(!restored.load(&log,sizeof(log)-1));
  auto bad=log;bad.next=ConnectionLog::Capacity;assert(!restored.load(&bad,sizeof(bad)));
  assert(!strcmp(connectionCauseName(ConnectionLog::DuplicateSlot),"duplicate slot"));
  assert(!strcmp(connectionKindName(ConnectionLog::Dropped),"dropped by switcher"));
  ConnectionLog empty;uint32_t none=0;empty.each([&](const ConnectionLog::Entry &){++none;});assert(!none);
}
