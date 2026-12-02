#ifndef UI_THEME_H
#define UI_THEME_H

#include <cstdint>

// Variant B "Tiles + big DRO": dark slate background with an amber accent.
namespace ui {

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

namespace color {
constexpr uint16_t Bg = rgb565(0x10, 0x14, 0x18);
constexpr uint16_t Surface = rgb565(0x1c, 0x23, 0x2b); // tiles, idle d-pad keys
constexpr uint16_t Chip = rgb565(0x23, 0x2a, 0x32);    // footer chips, inactive pills
constexpr uint16_t Text = rgb565(0xee, 0xee, 0xee);
constexpr uint16_t Muted = rgb565(0x8a, 0x96, 0xa3);
constexpr uint16_t Dim = rgb565(0x5a, 0x64, 0x70);
constexpr uint16_t Accent = rgb565(0xff, 0xb3, 0x47);   // amber
constexpr uint16_t OnAccent = rgb565(0x2a, 0x16, 0x00); // text on amber
constexpr uint16_t Ok = rgb565(0x77, 0xdd, 0x77);
constexpr uint16_t OnOk = rgb565(0x00, 0x33, 0x11);
constexpr uint16_t Danger = rgb565(0xff, 0x66, 0x66);
constexpr uint16_t OnDanger = rgb565(0x40, 0x00, 0x00);
constexpr uint16_t AxisX = rgb565(0xff, 0x77, 0x77);
constexpr uint16_t AxisY = rgb565(0x77, 0xdd, 0x77);
constexpr uint16_t AxisZ = rgb565(0x77, 0xbb, 0xff);
constexpr uint16_t Folder = rgb565(0x77, 0xbb, 0xff);
} // namespace color

// Corner radii: about three times rounder than the first mockup.
constexpr int RADIUS_TILE = 18;
constexpr int RADIUS_ROW = 10;
constexpr int RADIUS_CHIP = 8;

// The panel has rounded corners: keep the top and bottom rows away from the edges.
constexpr int SCREEN_W = 280;
constexpr int SCREEN_H = 240;
constexpr int SAFE_X = 16;
constexpr int STATUS_BASELINE = 18;
constexpr int CONTENT_TOP = 28;
constexpr int FOOTER_Y = 210;
constexpr int FOOTER_H = 20;

} // namespace ui

#endif // UI_THEME_H
