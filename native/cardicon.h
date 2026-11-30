#pragma once
#include "mymcpp/formats/PS2Icon.h"
#include <cstdint>
#include <vector>

// A save's own PS2 icon mesh and morph animation, rasterised only in the card browser.
class CardIcon {
 public:
  bool load(const std::vector<uint8_t>& data);
  bool render(double seconds, std::vector<uint32_t>& pixels) const;
  static constexpr int SIZE = 112;
 private:
  PS2Icon::Icon icon;
  float cx = 0, cy = 0, cz = 0, scale = 1;
};
