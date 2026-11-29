#pragma once
#include <algorithm>
#include <cstdint>

constexpr std::uint32_t strip_rows(std::uint32_t y) {
    constexpr std::uint32_t height = 360;
    constexpr std::uint32_t strip_height = 24;
    if (y >= height) return 0;
    return std::min(strip_height, height - y);
}
