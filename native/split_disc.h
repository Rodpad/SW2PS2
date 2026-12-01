#pragma once
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace SplitDisc {
inline bool numberedIsoFirst(const std::string& name) {
  std::string n = name;
  for (char& c : n) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  const size_t p = n.rfind(".iso.");
  if (p == std::string::npos) return false;
  const std::string suffix = n.substr(p + 5);
  return suffix == "0" || suffix == "00" || suffix == "000" || suffix == "1" || suffix == "01" || suffix == "001";
}
inline std::string isoTitle(const std::string& name) {
  if (!numberedIsoFirst(name)) return name;
  return name.substr(0, name.size() - (name.size() - name.find_last_of('.'))) ;
}
// USBExtreme uses a nonstandard big-endian CRC, including the terminating NUL.
inline uint32_t ulCrc(const std::string& title) {
  uint32_t tab[256], crc = 0;
  for (uint32_t t = 0; t < 256; ++t) {
    crc = t << 24;
    for (int i = 0; i < 8; ++i) crc = (crc & 0x80000000u) ? crc << 1 : (crc << 1) ^ 0x04C11DB7u;
    tab[255 - t] = crc;
  }
  for (size_t i = 0; i <= title.size(); ++i) {
    const unsigned char c = i == title.size() ? 0 : static_cast<unsigned char>(title[i]);
    crc = tab[c ^ (crc >> 24)] ^ (crc << 8);
  }
  return crc;
}
struct UlEntry { std::string name, filename, serial; unsigned parts; };
inline bool parseUlRecord(const unsigned char* r, UlEntry& out) {
  if (r[32] != 'u' || r[33] != 'l' || r[34] != '.' || r[47] == 0 || r[47] > 99) return false;
  size_t n = 0; while (n < 32 && r[n]) ++n;
  out.name.assign(reinterpret_cast<const char*>(r), n);
  size_t len = 0; while (len < 12 && r[35 + len]) ++len;
  const std::string id(reinterpret_cast<const char*>(r + 35), len);
  if (out.name.empty() || id.empty()) return false;
  for (char c : id) if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-' || c == '.')) return false;
  char buf[16]; std::snprintf(buf, sizeof buf, "%08X", ulCrc(out.name));
  out.filename = std::string("ul.") + buf + "." + id + ".00"; out.parts = r[47];
  out.serial.clear();
  for (char c : id) { if (c == '_') out.serial += '-'; else if (c != '.') out.serial += static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }
  return true;
}
}
