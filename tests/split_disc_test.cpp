#include "../native/split_disc.h"
#include <cassert>
#include <cstring>
int main() {
  using namespace SplitDisc;
  assert(numberedIsoFirst("Game.iso.0"));
  assert(numberedIsoFirst("Game.ISO.001"));
  assert(numberedIsoFirst("Game.iso.00"));
  assert(!numberedIsoFirst("Game.iso.02"));
  assert(!numberedIsoFirst("Game.chd.00"));
  assert(isoTitle("Game.iso.00") == "Game.iso");
  assert(ulCrc("TEST GAME") == 0x4A1A1D63u);
  unsigned char record[64] = {};
  std::memcpy(record, "TEST GAME", 9);
  std::memcpy(record + 32, "ul.SLUS_210.08", 14);
  record[47] = 4;
  UlEntry e;
  assert(parseUlRecord(record, e));
  assert(e.filename == "ul.4A1A1D63.SLUS_210.08.00");
  assert(e.parts == 4 && e.serial == "SLUS-21008");
  record[47] = 0;
  assert(!parseUlRecord(record, e));
}
