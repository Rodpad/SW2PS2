// Host test for the Switch Shift-JIS decoder, using ordinary text only.
// c++ -std=c++20 -D__SWITCH__ tests/sjis_test.cpp native/mymcpp/common/sjis.cpp -o /tmp/sw2-sjis-test && /tmp/sw2-sjis-test
#include "../native/mymcpp/common/sjis.h"
#include <cassert>
int main() {
  assert(ShiftJIS::toUtf8("\x82\x65\x82\x65\x81\x40\x83\x43\x83\x93\x83\x5e\x81\x5b") == "FF インター");
  assert(ShiftJIS::toUtf8("\x82\x60\x81\x7c\x82\x61\x81\x6d\x82\x50\x81\x6e") == "A-B[1]");
}
