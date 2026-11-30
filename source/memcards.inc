// Memory-card operations run only from the browser's settings, with the PS2 core stopped.
// The original is retained until a modified copy has been closed and checked.
#include "../native/mymcpp/formats/PS2MemoryCard.h"
#include "../native/mymcpp/formats/PS2SaveFile.h"
#include "../native/cardicon.h"
static int cardSlot = 0, cardSave = 0, cardImport = 0;
static bool cardDeleteArmed = false, cardFormatArmed = false, cardImportArmed = false, cardScanned = false;
struct CardSaveDetails { string name, title, subtitle; uint32_t size = 0; PS2McTod created{}, modified{}; std::shared_ptr<CardIcon> icon; gfx::Image* iconImage = nullptr; };
static vector<string> cardEntries, cardFiles;
static vector<CardSaveDetails> cardDetails;
static bool cardImportView = false, cardReadable = false;
static int cardGridTop = 0, cardImportTop = 0;
static uint32_t cardFree = 0, cardTotal = 0;
static double cardIconStarted = 0;
static void cardIconsRelease() { for (auto& d : cardDetails) { gfx::imageDestroy(d.iconImage); d.iconImage = nullptr; } }
static double cardArmedUntil = 0;
static string cardPath() { return string(DATA_DIR) + "/system/pcsx2/memcards/Mcd00" + std::to_string(cardSlot + 1) + ".ps2"; }
static string cardImportDir() { return string(DATA_DIR) + "/imports"; }
static void cardDisarm() { cardDeleteArmed = cardFormatArmed = cardImportArmed = false; }
static void cardScan() {
  cardIconsRelease();
  cardScanned = true; cardDisarm(); cardEntries.clear(); cardDetails.clear(); cardSave = 0; cardGridTop = 0; cardReadable = false; cardFree = cardTotal = 0;
  PS2MemoryCard card;
  if (card.open(cardPath())) {
    cardReadable = true;
    for (const auto& entry : card.listDir()) {
      if (entry.mode == 0xffff || !(entry.mode & DF_EXISTS) || !(entry.mode & DF_DIR) || entry.name == "." || entry.name == "..") continue;
      CardSaveDetails d; d.name = entry.name; d.created = entry.created; d.modified = entry.modified;
      d.title = card.getSaveTitle("/" + entry.name);
      d.subtitle = card.getSaveSubtitle("/" + entry.name);
      d.size = card.getSaveSize("/" + entry.name);
      auto iconData = card.getIconData("/" + entry.name);
      if (!iconData.empty()) { auto icon = std::make_shared<CardIcon>(); if (icon->load(iconData)) d.icon = std::move(icon); }
      if (d.title.find_first_not_of(" ?") == string::npos) d.title = d.name;
      std::replace(d.title.begin(), d.title.end(), '\n', ' ');
      std::replace(d.subtitle.begin(), d.subtitle.end(), '\n', ' ');
      cardDetails.push_back(d);
    }
    cardFree = card.getFreeSpace();
    const auto info = card.getCardInfo();
    cardTotal = info.allocatableCount * info.clusterSize;
    std::sort(cardDetails.begin(), cardDetails.end(), [](const CardSaveDetails& a, const CardSaveDetails& b) { return naturalLess(a.title, b.title); });
    for (const auto& entry : cardDetails) cardEntries.push_back(entry.name);
    card.close();
  }
  cardIconStarted = nowMs();
  cardFiles.clear(); cardImport = 0; cardImportTop = 0;
  mkdir(cardImportDir().c_str(), 0777);
  if (DIR* dir = opendir(cardImportDir().c_str())) {
    while (struct dirent* ent = readdir(dir)) {
      const string n = ent->d_name;
      if (n.empty() || n[0] == '.' || ent->d_type == DT_DIR) continue;
      // Expose only formats validated with our card adapter; other myMCpp loaders
      // need representative fixtures before they are safe to offer here.
      if (hasExt(n, ".psu") || hasExt(n, ".ps2")) cardFiles.push_back(n);
    }
    closedir(dir); std::sort(cardFiles.begin(), cardFiles.end());
  }
}
static void openMemoryCards() { gfx::loadFallbackFont("romfs:/fonts/NotoSansJP.ttf"); cardImportView = false; cardScan(); mode = "memcards"; }
static bool cardCopy(const string& src, const string& dst) {
  FILE* in = fopen(src.c_str(), "rb"); if (!in) return false;
  FILE* out = fopen(dst.c_str(), "wb"); if (!out) { fclose(in); return false; }
  char buffer[65536]; size_t n; bool ok = true;
  while ((n = fread(buffer, 1, sizeof buffer, in)) != 0) if (fwrite(buffer, 1, n, out) != n) { ok = false; break; }
  if (ferror(in) || fflush(out) != 0) ok = false;
  if (fclose(out) != 0) ok = false;
  fclose(in); if (!ok) remove(dst.c_str()); return ok;
}
// Confirm that files belonging to other saves survive an edit byte for byte.
static bool cardSnapshot(const string& path, const string& excluded, std::map<string, vector<uint8_t>>& files) {
  PS2MemoryCard card;
  if (!card.open(path) || !card.check()) return false;
  const auto roots = card.listDir();
  if (card.GetError().IsValid()) return false;
  for (const auto& dir : roots) {
    if (dir.mode == 0xffff || !(dir.mode & DF_EXISTS) || !(dir.mode & DF_DIR) || dir.name == "." || dir.name == ".." || dir.name == excluded) continue;
    files["dir:" + dir.name] = packDirEntry(dir);
    const auto contents = card.listDir("/" + dir.name);
    if (card.GetError().IsValid()) return false;
    for (const auto& entry : contents) {
      if (entry.mode == 0xffff || !(entry.mode & DF_EXISTS) || !(entry.mode & DF_FILE) || (entry.mode & DF_DIR)) continue;
      const string name = "/" + dir.name + "/" + entry.name;
      files["file:" + name] = card.readFile(name);
      if (card.GetError().IsValid()) return false;
    }
  }
  return true;
}
static bool cardOtherSavesUnchanged(const string& temp, const string& excluded) {
  std::map<string, vector<uint8_t>> before, after;
  if (!cardSnapshot(cardPath(), excluded, before) || !cardSnapshot(temp, excluded, after)) return false;
  for (const auto& kv : before) { auto it = after.find(kv.first); if (it == after.end() || it->second != kv.second) return false; }
  return true;
}
// Keep a uniquely named pre-operation card on the SD card as a recovery copy.
static bool cardCommit(const string& temp) {
  PS2MemoryCard verify;
  if (!verify.open(temp) || !verify.check()) { verify.close(); remove(temp.c_str()); showToast("Card check failed; original kept"); return false; }
  verify.close();
  const string path = cardPath();
  string backup = path + ".backup-" + std::to_string((long long)time(nullptr));
  for (int n = 1; exists(backup); ++n) backup = path + ".backup-" + std::to_string((long long)time(nullptr)) + "-" + std::to_string(n);
  if (rename(path.c_str(), backup.c_str()) != 0) { remove(temp.c_str()); showToast("Could not back up the card"); return false; }
  if (rename(temp.c_str(), path.c_str()) != 0) {
    if (rename(backup.c_str(), path.c_str()) != 0) showToast("Restore card from its backup file", 6000);
    else showToast("Could not replace the card; original restored");
    remove(temp.c_str()); return false;
  }
  return true;
}
static string cardTemp() { return cardPath() + ".sw2-new"; }
static void cardFormat() {
  if (!cardFormatArmed || nowMs() > cardArmedUntil) { cardDisarm(); cardFormatArmed = true; cardArmedUntil = nowMs() + 5000; showToast("Press again to format this card; all saves will be removed", 5000); return; }
  cardDisarm(); const string path = cardPath(), temp = cardTemp();
  if (exists(temp)) { showToast("Card temporary file exists; check it first"); return; }
  // An unformatted card has no readable filesystem, so determine its size from
  // the image length. The original is still backed up before replacement.
  struct stat st{};
  if (stat(path.c_str(), &st) != 0) { showToast("Could not read the card"); return; }
  int size = 0; bool withEcc = false;
  for (int mb : {8, 16, 32, 64}) {
    if (st.st_size == (off_t)mb * 1024 * 1024) { size = mb; withEcc = false; break; }
    if (st.st_size == (off_t)mb * 1024 * 528 * 2) { size = mb; withEcc = true; break; }
  }
  if (!size) { showToast("Unsupported card size"); return; }
  PS2MemoryCard fresh;
  if (!fresh.create(temp, size, !withEcc)) { fresh.close(); remove(temp.c_str()); showToast("Could not format the card"); return; }
  fresh.close(); if (cardCommit(temp)) { cardScan(); showToast("Card formatted; backup kept"); }
}
static void cardDelete() {
  if (cardEntries.empty() || cardSave < 0 || cardSave >= (int)cardEntries.size()) { showToast("Choose a save first"); return; }
  if (!cardDeleteArmed || nowMs() > cardArmedUntil) { cardDisarm(); cardDeleteArmed = true; cardArmedUntil = nowMs() + 5000; showToast("Press again to delete this save", 4000); return; }
  cardDisarm(); const string temp = cardTemp();
  if (exists(temp) || !cardCopy(cardPath(), temp)) { showToast("Could not copy the card"); return; }
  PS2MemoryCard card;
  if (!card.open(temp) || !card.check() || !card.remove("/" + cardEntries[cardSave])) {
    card.close(); remove(temp.c_str()); showToast("Could not delete the save; original kept"); return;
  }
  card.close();
  if (!cardOtherSavesUnchanged(temp, cardEntries[cardSave])) { remove(temp.c_str()); showToast("Card check failed; original kept"); return; }
  if (cardCommit(temp)) { cardScan(); showToast("Save deleted; card backup kept"); }
}
// Export to a new name, then verify the archive before publishing it.
static void cardExport() {
  if (cardSave < 0 || cardSave >= (int)cardEntries.size()) { showToast("Select a save first"); return; }
  const string dir = string(DATA_DIR) + "/exports";
  mkdir(dir.c_str(), 0777);
  const string base = dir + "/" + sanitize(cardEntries[cardSave]);
  string dest;
  for (int n = 0; n < 1000; ++n) {
    const string candidate = base + (n ? "-" + std::to_string(n + 1) : "") + ".psu";
    if (!exists(candidate) && !exists(candidate + ".new.psu")) { dest = candidate; break; }
  }
  if (dest.empty()) { showToast("Could not find a free export name"); return; }
  PS2MemoryCard card; PS2SaveFile save;
  if (!card.open(cardPath()) || !card.check() || !card.exportSaveFile("/" + cardEntries[cardSave], save)) {
    card.close(); showToast("Could not read this save"); return;
  }
  card.close();
  const string temp = dest + ".new.psu";
  if (!save.save(temp, SaveFormat::EMS)) { remove(temp.c_str()); showToast("Could not export this save"); return; }
  PS2SaveFile check;
  bool ok = check.load(temp) && check.getEntries().size() == save.getEntries().size();
  for (size_t i = 0; ok && i < save.getEntries().size(); ++i)
    ok = check.getEntries()[i].dirEntry.name == save.getEntries()[i].dirEntry.name && check.getEntries()[i].data == save.getEntries()[i].data;
  if (!ok || rename(temp.c_str(), dest.c_str()) != 0) { remove(temp.c_str()); showToast("Could not verify or finish the export"); return; }
  showToast("Save exported to /switch/sw2ps2/exports", 5000);
}
static void cardImportFile() {
  if (cardFiles.empty() || cardImport < 0 || cardImport >= (int)cardFiles.size()) { showToast("Add a save to /switch/sw2ps2/imports"); return; }
  const string file = cardImportDir() + "/" + cardFiles[cardImport], temp = cardTemp();
  const bool whole = hasExt(file, ".ps2");
  if (whole && (!cardImportArmed || nowMs() > cardArmedUntil)) { cardDisarm(); cardImportArmed = true; cardArmedUntil = nowMs() + 5000; showToast("Press again to replace this card with the imported card", 5000); return; }
  cardDisarm();
  if (exists(temp)) { showToast("Card temporary file exists; check it first"); return; }
  if (whole) {
    if (!cardCopy(file, temp)) { showToast("Could not copy the imported card"); return; }
  } else {
    PS2SaveFile save;
    if (!save.load(file)) { showToast("Could not read this save file"); return; }
    // Each file occupies whole clusters. This lower bound avoids claiming a save will fit:
    // directory entries can require additional space, which the import checks on the copy.
    PS2MemoryCard source;
    if (!source.open(cardPath()) || !source.check()) { source.close(); showToast("Could not read this card"); return; }
    const auto info = source.getCardInfo();
    const uint32_t free = source.getFreeSpace(), cluster = info.clusterSize;
    source.close();
    uint64_t minimum = 0;
    if (cluster) for (const auto& entry : save.getEntries()) if (!(entry.dirEntry.mode & DF_DIR))
      minimum += ((uint64_t)entry.data.size() + cluster - 1) / cluster * cluster;
    if (minimum > free) { showToast("Not enough free space on this card", 5000); return; }
    if (!cardCopy(cardPath(), temp)) { showToast("Could not copy the card"); return; }
    PS2MemoryCard card;
    if (!card.open(temp) || !card.check() || !card.importSaveFile(save)) {
      const string error = card.GetError().GetDescription();
      card.close(); remove(temp.c_str());
      showToast(error.find("free clusters") != string::npos ? "Not enough free space on this card" : "Could not import; the save may already exist or the card is full", 5000); return;
    }
    card.close();
    if (!cardOtherSavesUnchanged(temp, "")) { remove(temp.c_str()); showToast("Card check failed; original kept"); return; }
  }
  if (cardCommit(temp)) { cardScan(); showToast("Import complete; card backup kept"); }
}
