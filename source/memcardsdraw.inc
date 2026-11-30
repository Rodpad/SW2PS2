// Memory-card browser. The core is stopped while this screen is open.
static string cardDate(const PS2McTod& t) {
  if (t.year < 1980 || t.year > 2100 || t.month < 1 || t.month > 12 || t.mday < 1 || t.mday > 31) return "Unknown";
  char buf[32]; snprintf(buf, sizeof buf, "%02u/%02u/%04u  %02u:%02u", t.mday, t.month, t.year, t.hour, t.min); return buf;
}
static string cardSize(uint32_t n) {
  char buf[32]; if (n >= 1024 * 1024) snprintf(buf, sizeof buf, "%.1f MB", n / 1048576.0);
  else snprintf(buf, sizeof buf, "%u KB", (n + 1023) / 1024); return buf;
}
static void cardAction(const string& key, const string& label, float x, float y, float w, u64 button, bool active = false) {
  const bool held = touchHolding(x, y - 4, w, btnH() + 8);
  gfx::rect(x, y, w, btnH(), held ? col(C_ACCENT) : active ? col(C_SEL) : col(C_BG), BTN_RADIUS, 1, col(held || active ? C_ACCENT : C_LINE));
  const float kw = 30, kx = x + (w - (kw + 10 + gfx::textWidth(label, BTN_TEXT))) / 2, ky = y + (btnH() - kw) / 2;
  const int fi = key == "A" ? 0 : key == "B" ? 1 : key == "X" ? 2 : key == "Y" ? 3 : -1;
  const Color fill = keyFillOf(fi), ink = keyInkOf(fi);
  if (fi >= 0 && singleJoyConConnected) {
    gfx::rect(kx, ky, kw, kw, fill, kw / 2);
    drawFaceGlyph(fi, kx + (kw - glyphWidth(20)) / 2, ky + (kw - 20 * 1.25f) / 2, 20, ink);
  } else gfx::badge(key, kx, ky, kw, kw, kw / 2, fill, key.size() > 1 ? 13 : 18, ink, gfx::BOLD);
  buttonTextMid(label, kx + kw + 10, y, btnH(), BTN_TEXT, held ? col(C_PANEL) : col(C_TEXT));
  addHit(x, y - 4, w, btnH() + 8, [button] { touchPress |= button; });
}
static void cardKeepVisible() {
  const int row = cardSave / 4, rows = ((int)cardDetails.size() + 3) / 4;
  if (row < cardGridTop) cardGridTop = row;
  if (row >= cardGridTop + 3) cardGridTop = row - 2;
  cardGridTop = std::max(0, std::min(cardGridTop, std::max(0, rows - 3)));
}
static void drawMemoryCards() {
  if ((cardDeleteArmed || cardFormatArmed || cardImportArmed) && nowMs() > cardArmedUntil) cardDisarm();
  const float x = 46, y = 38, width = gfx::UI_W - 92, height = gfx::UI_H - 76;
  gfx::rect(x, y, width, height, col(C_PANEL), 14, 1, col(C_LINE));
  const float cx = x + 26, cy = y + 20, inner = width - 52;
  // The logo and card selectors share the same header row as the game browser.
  gfx::rect(cx, cy + (btnH() - 26) / 2, 10, 26, col(C_ACCENT), 2);
  { const bool it = gfx::italic; gfx::italic = false; textMid(APP_NAME, cx + 22, cy, btnH(), 26, col(C_TEXT), gfx::BOLD); gfx::italic = it; }
  const float selectorX = cx + 230;
  cardAction("L", "Card 1", selectorX, cy, 155, B_L, cardSlot == 0);
  cardAction("R", "Card 2", selectorX + 165, cy, 155, B_R, cardSlot == 1);
  string capacity = cardReadable ? std::to_string(cardDetails.size()) + (cardDetails.size() == 1 ? " save  ·  " : " saves  ·  ") + cardSize(cardTotal >= cardFree ? cardTotal - cardFree : 0) + " used  ·  " + cardSize(cardFree) + " free" : "Card is empty or unformatted";
  buttonTextMid("Memory cards  ·  " + capacity, selectorX + 345, cy, btnH(), 18, col(C_DIM));
  const float areaY = cy + btnH() + 16, footerY = y + height - 78;
  const float gridW = inner * 0.66f, detailX = cx + gridW + 20, detailW = inner - gridW - 20;
  const float areaH = footerY - areaY - 16;
  gfx::rect(cx, areaY, gridW, areaH, col(C_BG), 10, 1, col(C_LINE));
  gfx::rect(detailX, areaY, detailW, areaH, col(C_BG), 10, 1, col(C_LINE));
  if (cardImportView) {
    gfx::text("Import a save or card", cx + 20, areaY + 15, 21, col(C_TEXT), gfx::BOLD);
    gfx::text("Put .psu or .ps2 files in /switch/sw2ps2/imports", cx + 20, areaY + 47, 16, col(C_DIM));
    const float rowH = 46, listY = areaY + 77; const int vis = std::max(1, (int)((areaH - 90) / rowH));
    if (cardFiles.empty()) textMid("No import files found", cx + 20, listY, rowH, 18, col(C_DIM));
    for (int k = 0; k < vis && cardImportTop + k < (int)cardFiles.size(); ++k) {
      int i = cardImportTop + k; float ry = listY + k * rowH;
      bool active = i == cardImport || touchHolding(cx + 10, ry, gridW - 20, rowH);
      if (active) gfx::rect(cx + 10, ry, gridW - 20, rowH, col(C_SEL), 6);
      textMid(gfx::ellipsize(cardFiles[i], gridW - 48, 18), cx + 22, ry, rowH, 18, col(C_TEXT));
      addHit(cx + 10, ry, gridW - 20, rowH, [i] { if (cardImport == i) touchPress |= B_A; else { cardImport = i; cardDisarm(); } });
    }
    addHit(cx + 8, listY, gridW - 16, areaH - 86, nullptr, [vis](int rows) { cardImportTop = std::max(0, std::min(std::max(0, (int)cardFiles.size() - vis), cardImportTop + rows)); touchScrolled = true; });
    gfx::text("Import", detailX + 20, areaY + 20, 23, col(C_TEXT), gfx::BOLD);
    auto lines = wrap("A .psu adds one save. A .ps2 replaces the selected card after confirmation. A recovery copy is kept.", detailW - 40, 18);
    for (size_t i = 0; i < lines.size(); ++i) gfx::text(lines[i], detailX + 20, areaY + 65 + i * 26, 18, col(C_DIM));
    cardAction("A", cardImportArmed ? "Confirm" : "Import", cx, footerY, 230, B_A, cardImportArmed);
    cardAction("Y", "Refresh", cx + 242, footerY, 200, B_Y);
    cardAction("B", "Back", cx + 454, footerY, 180, B_B);
    return;
  }
  const float gap = 12, cellW = (gridW - 5 * gap) / 4, cellH = (areaH - 4 * gap) / 3;
  const int first = cardGridTop * 4;
  // Redraw every visible model each presented frame, keeping their motion in step.
  const double iconTime = (nowMs() - cardIconStarted) / 1000.0;
  for (int i = first; i < std::min(first + 12, (int)cardDetails.size()); ++i) {
    auto& d = cardDetails[i];
    if (!d.icon) continue;
    std::vector<uint32_t> pixels;
    if (d.icon->render(iconTime, pixels)) {
      if (!d.iconImage) d.iconImage = gfx::imageCreate(CardIcon::SIZE, CardIcon::SIZE);
      gfx::imageUpload(d.iconImage, pixels.data());
    }
  }
  if (cardDetails.empty()) textMid(cardReadable ? "No saves on this card" : "No readable card in this slot", cx + 20, areaY + 20, 54, 19, col(C_DIM));
  for (int i = first; i < std::min(first + 12, (int)cardDetails.size()); ++i) {
    const int n = i - first; float tx = cx + gap + (n % 4) * (cellW + gap), ty = areaY + gap + (n / 4) * (cellH + gap);
    const bool active = i == cardSave || touchHolding(tx, ty, cellW, cellH);
    gfx::rect(tx, ty, cellW, cellH, col(active ? C_SEL : C_PANEL), 8, active ? 2 : 1, col(active ? C_ACCENT : C_LINE));
    float ih = std::min(100.0f, cellH * 0.60f), iw = ih, ix = tx + (cellW - iw) / 2, iy = ty + 8;
    if (cardDetails[i].iconImage) gfx::imageDraw(cardDetails[i].iconImage, ix, iy, iw, ih);
    else if (!cardDetails[i].icon) {
      if (cardDetails[i].name.size() >= 11 && cardDetails[i].name.compare(cardDetails[i].name.size() - 11, 11, "DATA-SYSTEM") == 0) {
        gfx::textCentered("PS2", ix + iw / 2, iy + ih / 2, 30, col(C_ACCENT), gfx::BOLD);
      } else {
        float fw = iw * 0.6f, fh = ih * 0.54f, fx = tx + (cellW - fw) / 2, fy = iy + (ih - fh) / 2;
        gfx::rect(fx, fy, fw, fh, col(C_LINE), 5, 1, col(C_DIM));
        gfx::rect(fx + fw * 0.2f, fy + fh * 0.2f, fw * 0.6f, fh * 0.2f, col(C_BG), 2);
      }
    }
    float titleY = iy + ih + 8;
    const float textPad = 16;
    textMid(gfx::ellipsize(cardDetails[i].title, cellW - 2 * textPad, 16, gfx::BOLD), tx + textPad, titleY, 24, 16, col(C_TEXT), gfx::BOLD);
    if (cellH > 140) textMid(cardSize(cardDetails[i].size), tx + textPad, titleY + 25, 22, 14, col(C_DIM));
    addHit(tx, ty, cellW, cellH, [i] { cardSave = i; cardDisarm(); });
  }
  addHit(cx, areaY, gridW, areaH, nullptr, [](int rows) { int total = ((int)cardDetails.size() + 3) / 4; cardGridTop = std::max(0, std::min(std::max(0, total - 3), cardGridTop + rows)); touchScrolled = true; });
  const int gridRows = ((int)cardDetails.size() + 3) / 4;
  if (gridRows > 3) scrollbar(cx + gridW - barW(), areaY + 6, areaH - 12, gridRows, 3, cardGridTop, &cardGridTop);
  if (!cardDetails.empty() && cardSave >= 0 && cardSave < (int)cardDetails.size()) {
    const auto& d = cardDetails[cardSave];
    float dx = detailX + 20, dy = areaY + 20, dw = detailW - 40;
    gfx::text("Save details", dx, dy, 22, col(C_TEXT), gfx::BOLD); dy += 39;
    auto lines = wrap(d.title, dw, 20, gfx::BOLD);
    for (size_t i = 0; i < lines.size() && i < 2; ++i) { gfx::text(lines[i], dx, dy, 20, col(C_TEXT), gfx::BOLD); dy += 27; }
    if (!d.subtitle.empty() && d.subtitle != d.title) { gfx::text(gfx::ellipsize(d.subtitle, dw, 16), dx, dy, 16, col(C_DIM)); dy += 28; }
    dy += 12;
    for (const auto& row : vector<std::pair<string, string>>{{"Save ID", d.name}, {"Size", cardSize(d.size)}, {"Created", cardDate(d.created)}, {"Modified", cardDate(d.modified)}}) {
      gfx::text(row.first, dx, dy, 16, col(C_DIM)); dy += 23;
      gfx::text(gfx::ellipsize(row.second, dw, 18), dx, dy, 18, col(C_TEXT)); dy += 39;
    }
  }
  cardAction("A", "Export", cx, footerY, 165, B_A);
  cardAction("X", "Import", cx + 177, footerY, 165, B_X);
  cardAction("Y", cardDeleteArmed ? "Confirm" : "Delete save", cx + 354, footerY, 210, B_Y, cardDeleteArmed);
  cardAction("-", cardFormatArmed ? "Confirm" : "Format card", cx + 576, footerY, 210, B_MINUS, cardFormatArmed);
  cardAction("B", "Back", cx + 798, footerY, 165, B_B);
}
static void memoryCardsInput(const Nav& ev, u64 pressed) {
  if (cardImportView) {
    if (pressed & B_B) { cardImportView = false; cardDisarm(); return; }
    if (pressed & (B_L | B_R)) { cardSlot = (pressed & B_R) ? 1 : 0; cardScan(); return; }
    int n = (int)cardFiles.size();
    if (n && (ev.up || ev.down)) { cardImport = std::max(0, std::min(n - 1, cardImport + (ev.down ? 1 : -1))); cardDisarm(); }
    const int visible = std::max(1, (int)((gfx::UI_H - 76 - 78 - (20 + btnH() + 16) - 16 - 90) / 46));
    if (cardImport < cardImportTop) cardImportTop = cardImport;
    if (cardImport >= cardImportTop + visible) cardImportTop = cardImport - visible + 1;
    if (pressed & B_Y) { cardScan(); showToast("Import files refreshed"); }
    if (pressed & B_A) cardImportFile();
    return;
  }
  if (pressed & B_B) { cardDisarm(); cardIconsRelease(); cardDetails.clear(); mode = "settings"; return; }
  if (pressed & (B_L | B_R)) { cardSlot = (pressed & B_R) ? 1 : 0; cardScan(); return; }
  int n = (int)cardDetails.size(), old = cardSave;
  if (n) {
    if (pressed & B_LEFT) cardSave = std::max(0, cardSave - 1);
    if (pressed & B_RIGHT) cardSave = std::min(n - 1, cardSave + 1);
    if (ev.up) cardSave = std::max(0, cardSave - 4);
    if (ev.down) cardSave = std::min(n - 1, cardSave + 4);
    if (old != cardSave) cardDisarm();
    if (old != cardSave || !touchScrolled) cardKeepVisible();
  }
  if (pressed & B_A) { cardDisarm(); cardExport(); return; }
  if (pressed & B_X) { cardImportView = true; cardDisarm(); return; }
  if (pressed & B_Y) cardDelete();
  if (pressed & B_MINUS) cardFormat();
}
