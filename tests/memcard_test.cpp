// Host test: use disposable synthetic cards only.
// c++ -std=c++20 -I native/mymcpp/formats tests/memcard_test.cpp native/mymcpp/formats/*.cpp native/mymcpp/common/*.cpp -lz -liconv -o /tmp/sw2-memcard-test && /tmp/sw2-memcard-test
#include "PS2MemoryCard.h"
#include "PS2SaveFile.h"
#include <cstdio>
int main() {
  const char *a="/tmp/sw2-synthetic-a.ps2", *b="/tmp/sw2-synthetic-b.ps2", *p="/tmp/sw2-synthetic-save.psu";
  PS2MemoryCard card;
  if (!card.create(a,8,false) || !card.check()) return 1;
  if (!card.makeDir("/TEST") || !card.writeFile("/TEST/hello", {1,2,3,4})) return 2;
  PS2SaveFile save;
  if (!card.exportSaveFile("/TEST", save) || !save.save(p, SaveFormat::EMS)) return 3;
  PS2SaveFile verified;
  if (!verified.load(p) || verified.getEntries().size() != save.getEntries().size()) return 8;
  for (size_t i = 0; i < save.getEntries().size(); ++i)
    if (verified.getEntries()[i].dirEntry.name != save.getEntries()[i].dirEntry.name || verified.getEntries()[i].data != save.getEntries()[i].data) return 9;
  card.close();
  if (!card.open(a) || !card.check() || card.readFile("/TEST/hello") != std::vector<uint8_t>({1,2,3,4})) return 4;
  if (!card.remove("/TEST") || !card.check() || card.hasEntry("/TEST")) return 5;
  card.close();
  PS2SaveFile imported;
  if (!imported.load(p) || !card.create(b,8,false) || !card.importSaveFile(imported) || !card.check()) return 6;
  if (card.readFile("/TEST/hello") != std::vector<uint8_t>({1,2,3,4})) return 7;
  card.close(); std::remove(a); std::remove(b); std::remove(p); std::remove("/tmp/sw2-synthetic-save.max"); return 0;
}
