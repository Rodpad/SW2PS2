// Host test: synthetic PS2 model; no card or game files required.
// c++ -O2 -std=c++20 -I native tests/cardicon_test.cpp native/cardicon.cpp native/mymcpp/formats/PS2Icon.cpp -o /tmp/sw2-cardicon-test && /tmp/sw2-cardicon-test
#include "cardicon.h"
#include <cassert>
#include <cstdint>
#include <vector>
static void u32(std::vector<uint8_t>& b, uint32_t n) { for (int i=0;i<4;i++) b.push_back(n >> (i*8)); }
static void u16(std::vector<uint8_t>& b, int16_t n) { b.push_back(uint16_t(n)); b.push_back(uint16_t(n)>>8); }
int main() {
 std::vector<uint8_t> data; u32(data,0x10000); u32(data,1); u32(data,0); u32(data,0); u32(data,3);
 for (int i=0;i<3;i++) {
  u16(data, i==0?-1200:i==1?1200:0); u16(data,i==2?-1200:1200); u16(data,i==0?-700:i==1?700:0); u16(data,0);
  u16(data,0); u16(data,0); u16(data,-4096); u16(data,0); u16(data,0); u16(data,0);
  data.insert(data.end(),{128,128,128,255});
 }
 u32(data,1); u32(data,60); u32(data,0x3f800000); u32(data,0); u32(data,0);
 CardIcon icon; assert(icon.load(data)); std::vector<uint32_t> a,b;
 assert(icon.render(0,a) && icon.render(1,b)); assert(a.size()==CardIcon::SIZE*CardIcon::SIZE);
 bool drawn=false; for(auto pixel:a) if(pixel>>24) drawn=true;
 assert(drawn && a!=b); data.resize(10); CardIcon invalid; assert(!invalid.load(data));
}
