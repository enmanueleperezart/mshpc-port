// SPDX-License-Identifier: GPL-3.0-only
// Where this game's ROMs have the portraits of its icon (rom_icon.cpp): the numbers of their tiles, where each goes on
// the screen and the addresses of their colours in the program. The pictures and the colours stay in the ROMs.
#pragma once

#include <cstddef>
#include <cstdint>

namespace port::rom_icon {

struct Tile {
    int16_t x, y;
    uint32_t tile;
    uint8_t flip, palette, w, h; // (flip: 1 sideways, 2 upside down; w, h: 16 x 16 tiles)
};
inline constexpr int kRamp = 6;
struct Portrait {
    size_t first, count;          // its tiles
    int left, top, right, bottom; // the part of the screen taken
    double scale;
    int x, y; // where it goes in the icon, 1024 x 1024
    bool turned;
    int side; // (two portraits: -1 left, 1 right)
    uint32_t ramp[kRamp]; // the rays behind it
    double more;          // ... and how much brighter
};

// The game's data all this reads, summed: another set's is not drawn
inline constexpr uint32_t kSum = 0xC4C0DF6E;
inline constexpr bool kWeb = true;
// Two portraits: where the line between them is, at the icon's top and bottom (one: -1)
inline constexpr int kSeamTop = -1, kSeamBottom = -1;
inline constexpr uint32_t kFrame[5] = {0x601028, 0x981C30, 0xD03838, 0xF07050, 0xFFC090};
inline constexpr uint32_t kPalettes[] = {0x187610, 0x187630, 0x187650, 0x187670, 0x1876F0};
inline constexpr Portrait kPortraits[] = {
    // Spider-Man
    {0, 53, 48, 0, 178, 112, 9.5, -86, 16, false, -1, {0x401004, 0x783008, 0xB85C0C, 0xE89018, 0xF8C030, 0xFFF080}, 2.4},
};
inline constexpr Tile kTiles[] = {
    {48, 0, 0x1937B, 1, 4, 1, 1}, {64, 0, 0x1937A, 1, 2, 1, 1}, {80, 0, 0x19379, 1, 2, 1, 1}, {96, 0, 0x19378, 1, 2, 1, 1},
    {112, 0, 0x1AEC5, 0, 2, 1, 1}, {128, 0, 0x1AEC6, 0, 4, 1, 1}, {144, 0, 0x19375, 1, 4, 1, 1}, {48, 16, 0x1938B, 1, 4, 1, 1},
    {64, 16, 0x1938A, 1, 2, 1, 1}, {80, 16, 0x19389, 1, 2, 1, 1}, {96, 16, 0x19388, 1, 2, 1, 1}, {112, 16, 0x19387, 1, 2, 1, 1},
    {128, 16, 0x19386, 1, 4, 1, 1}, {144, 16, 0x19385, 1, 4, 1, 1}, {160, 16, 0x19384, 1, 4, 1, 1}, {176, 16, 0x19383, 1, 4, 1, 1},
    {48, 32, 0x1939B, 1, 3, 1, 1}, {64, 32, 0x1939A, 1, 3, 1, 1}, {80, 32, 0x19399, 1, 3, 1, 1}, {96, 32, 0x19398, 1, 2, 1, 1},
    {112, 32, 0x19397, 1, 2, 1, 1}, {128, 32, 0x19396, 1, 2, 1, 1}, {144, 32, 0x19395, 1, 2, 1, 1}, {160, 32, 0x19394, 1, 4, 1, 1},
    {48, 48, 0x193A9, 1, 3, 1, 1}, {64, 48, 0x193A8, 1, 1, 1, 1}, {80, 48, 0x193A7, 1, 2, 1, 1}, {96, 48, 0x193A6, 1, 2, 1, 1},
    {112, 48, 0x193A5, 1, 2, 1, 1}, {128, 48, 0x193A4, 1, 2, 1, 1}, {144, 48, 0x193A3, 1, 2, 1, 1}, {160, 48, 0x193A2, 1, 2, 1, 1},
    {48, 64, 0x193B5, 1, 0, 1, 1}, {64, 64, 0x193B4, 1, 1, 1, 1}, {80, 64, 0x193B3, 1, 1, 1, 1}, {96, 64, 0x193B2, 1, 2, 1, 1},
    {112, 64, 0x193B1, 1, 2, 1, 1}, {128, 64, 0x193B0, 1, 2, 1, 1}, {144, 64, 0x193AF, 1, 2, 1, 1}, {48, 80, 0x193C0, 1, 1, 1, 1},
    {64, 80, 0x193BF, 1, 1, 1, 1}, {80, 80, 0x193BE, 1, 1, 1, 1}, {96, 80, 0x193BD, 1, 2, 1, 1}, {112, 80, 0x193BC, 1, 2, 1, 1},
    {128, 80, 0x193BB, 1, 2, 1, 1}, {144, 80, 0x193BA, 1, 2, 1, 1}, {48, 96, 0x193CB, 1, 3, 1, 1}, {64, 96, 0x193CA, 1, 4, 1, 1},
    {80, 96, 0x193C9, 1, 1, 1, 1}, {96, 96, 0x193C8, 1, 1, 1, 1}, {112, 96, 0x193C7, 1, 1, 1, 1}, {128, 96, 0x193C6, 1, 1, 1, 1},
    {144, 96, 0x193C5, 1, 2, 1, 1},
};

} // namespace port::rom_icon
