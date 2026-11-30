// SPDX-FileCopyrightText: 2025-2026 SternXD
// SPDX-License-Identifier: GPL-3.0+

#include "sjis.h"
#ifdef __SWITCH__
#include "sjis_table.inc"
#endif



#if defined(__SWITCH__)
// Save directory names remain in their original bytes; this adapter is only for display.
#elif defined(_WIN32)
#include <windows.h>
#else
#include <iconv.h>

#endif

// SW2PS2 does not require normalisation for save names.
std::string ShiftJIS::normalize(const std::string& value) { return value; }

std::string ShiftJIS::toUtf8(const std::string& sjis, bool normalizeResult)
{
#ifdef __SWITCH__
  std::string result;
  auto append = [&](uint32_t cp) {
    if (cp < 0x80) result += static_cast<char>(cp);
    else if (cp < 0x800) { result += static_cast<char>(0xc0 | (cp >> 6)); result += static_cast<char>(0x80 | (cp & 63)); }
    else { result += static_cast<char>(0xe0 | (cp >> 12)); result += static_cast<char>(0x80 | ((cp >> 6) & 63)); result += static_cast<char>(0x80 | (cp & 63)); }
  };
  for (size_t i = 0; i < sjis.size(); ++i) {
    unsigned char a = static_cast<unsigned char>(sjis[i]);
    if (a < 0x80) { append(a); continue; }
    if (a >= 0xa1 && a <= 0xdf) { append(0xff61 + a - 0xa1); continue; }
    if (((a >= 0x81 && a <= 0x9f) || (a >= 0xe0 && a <= 0xef)) && i + 1 < sjis.size()) {
      unsigned char b = static_cast<unsigned char>(sjis[++i]);
      int row = a <= 0x9f ? a - 0x81 : 31 + a - 0xe0;
      int col = b >= 0x40 && b <= 0x7e ? b - 0x40 : b >= 0x80 && b <= 0xfc ? 63 + b - 0x80 : -1;
      uint32_t cp = col < 0 ? 0 : sjisPairs[row * 188 + col];
      append(cp ? cp : 0xfffd);
    } else append(0xfffd);
  }
  return result;
#elif defined(_WIN32)
	if (sjis.empty())
		return "";

	// Convert Shift-JIS to UTF-16
	int wideLen = MultiByteToWideChar(932, 0, sjis.c_str(), static_cast<int>(sjis.size()), nullptr, 0);
	if (wideLen == 0)
		return "";

	std::wstring wideStr(wideLen, 0);
	MultiByteToWideChar(932, 0, sjis.c_str(), static_cast<int>(sjis.size()), &wideStr[0], wideLen);

	// Convert UTF-16 to UTF-8
	int utf8Len = WideCharToMultiByte(CP_UTF8, 0, wideStr.c_str(), static_cast<int>(wideStr.size()), nullptr, 0, nullptr, nullptr);
	if (utf8Len == 0)
		return "";

	std::string result(utf8Len, 0);
	WideCharToMultiByte(CP_UTF8, 0, wideStr.c_str(), static_cast<int>(wideStr.size()), &result[0], utf8Len, nullptr, nullptr);

	// Apply normalization if requested
	if (normalizeResult)
	{
		result = normalize(result);
	}

	return result;
#else
	// Use iconv for POSIX systems (Linux/macOS)
	if (sjis.empty())
		return "";

	iconv_t cd = iconv_open("UTF-8", "SHIFT_JIS");
	if (cd == reinterpret_cast<iconv_t>(-1))
	{
		// iconv not available or encoding not supported, return as is
		return sjis;
	}

	size_t inBytesLeft = sjis.size();
	size_t outBytesLeft = sjis.size() * 4 + 4; // UTF-8 can expand
	std::string result(outBytesLeft, '\0');

	char* inBuf = const_cast<char*>(sjis.data());
	char* outBuf = &result[0];
	char* outStart = outBuf;

	size_t convResult = iconv(cd, &inBuf, &inBytesLeft, &outBuf, &outBytesLeft);
	iconv_close(cd);

	if (convResult == static_cast<size_t>(-1))
	{
		// Conversion error, return input as is
		return sjis;
	}

	result.resize(outBuf - outStart);

	// Apply normalization if requested
	if (normalizeResult)
	{
		result = normalize(result);
	}

	return result;
#endif
}

std::string ShiftJIS::fromUtf8(const std::string& utf8)
{
#ifdef __SWITCH__
  return utf8;
#elif defined(_WIN32)
	if (utf8.empty())
		return "";

	// Convert UTF-8 to UTF-16
	int wideLen = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), nullptr, 0);
	if (wideLen == 0)
		return "";

	std::wstring wideStr(wideLen, 0);
	MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), &wideStr[0], wideLen);

	// Convert UTF-16 to Shift-JIS (codepage 932)
	int sjisLen = WideCharToMultiByte(932, 0, wideStr.c_str(), static_cast<int>(wideStr.size()), nullptr, 0, nullptr, nullptr);
	if (sjisLen == 0)
		return "";

	std::string result(sjisLen, 0);
	WideCharToMultiByte(932, 0, wideStr.c_str(), static_cast<int>(wideStr.size()), &result[0], sjisLen, nullptr, nullptr);

	return result;
#else
	// Use iconv for POSIX systems (Linux/macOS)
	if (utf8.empty())
		return "";

	iconv_t cd = iconv_open("SHIFT_JIS", "UTF-8");
	if (cd == reinterpret_cast<iconv_t>(-1))
	{
		// iconv not available or encoding not supported, return as is
		return utf8;
	}

	size_t inBytesLeft = utf8.size();
	size_t outBytesLeft = utf8.size() * 2 + 2; // SJIS is at most 2 bytes per char
	std::string result(outBytesLeft, '\0');

	char* inBuf = const_cast<char*>(utf8.data());
	char* outBuf = &result[0];
	char* outStart = outBuf;

	size_t convResult = iconv(cd, &inBuf, &inBytesLeft, &outBuf, &outBytesLeft);
	iconv_close(cd);

	if (convResult == static_cast<size_t>(-1))
	{
		// Conversion error, return input as is
		return utf8;
	}

	result.resize(outBuf - outStart);
	return result;
#endif
}

bool ShiftJIS::isLeadByte(uint8_t byte)
{
	return (byte >= 0x81 && byte <= 0x9F) || (byte >= 0xE0 && byte <= 0xFC);
}

int ShiftJIS::charLength(const uint8_t* str)
{
	if (!str)
		return 0;

	uint8_t byte = *str;

	if (byte == 0)
		return 0;
	if (byte < 0x80)
		return 1; // ASCII
	if ((byte >= 0x81 && byte <= 0x9F) || (byte >= 0xE0 && byte <= 0xFC))
	{
		return 2; // Double-byte
	}
	if (byte >= 0xA0 && byte <= 0xDF)
		return 1;

	return 1;
}
