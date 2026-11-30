// SW2PS2 adapter for myMCpp: errors are returned through MyMcError.
#pragma once
#include <utility>
class Logger { public:
  template<class... T> static void error(const char*, T&&...) {}
  template<class... T> static void warn(const char*, T&&...) {}
  template<class... T> static void debug(const char*, T&&...) {}
  template<class... T> static void info(const char*, T&&...) {}
};
