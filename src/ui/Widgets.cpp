#include "Widgets.h"

#include <cmath>

namespace ui {

void clear(lilka::Canvas& canvas) {
    canvas.fillScreen(color::Bg);
}

int textWidth(lilka::Canvas& canvas, const char* text) {
    int16_t x1, y1;
    uint16_t w, h;
    canvas.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
    return w;
}

void drawText(lilka::Canvas& canvas, const char* text, int x, int baseline, uint16_t textColor, int align) {
    int w = align == 0 ? 0 : textWidth(canvas, text);
    int left = align == 1 ? x - w / 2 : (align == 2 ? x - w : x);
    canvas.setTextColor(textColor);
    canvas.setCursor(left, baseline);
    canvas.print(text);
}

int drawPill(lilka::Canvas& canvas, int x, int y, int h, const char* text, uint16_t bg, uint16_t fg) {
    canvas.setFont(FONT_6x12);
    int w = textWidth(canvas, text) + 14;
    canvas.fillRoundRect(x, y, w, h, RADIUS_CHIP, bg);
    drawText(canvas, text, x + w / 2, y + h / 2 + 4, fg, 1);
    return w;
}

void drawStatusBar(lilka::Canvas& canvas, const char* title, const char* state, uint16_t bg, uint16_t fg) {
    canvas.setFont(FONT_6x12);
    drawText(canvas, title, SAFE_X + 6, STATUS_BASELINE, color::Muted);
    if (state != nullptr && state[0] != '\0') {
        int w = textWidth(canvas, state) + 14;
        drawPill(canvas, SCREEN_W - SAFE_X - 6 - w, STATUS_BASELINE - 12, 16, state, bg, fg);
    }
}

void drawFooter(lilka::Canvas& canvas, std::initializer_list<Hint> hints) {
    canvas.setFont(FONT_6x12);
    int x = SAFE_X + 4;
    const int baseline = FOOTER_Y + FOOTER_H / 2 + 4;
    for (const Hint& hint : hints) {
        int keyW = textWidth(canvas, hint.key);
        bool hasLabel = hint.label != nullptr && hint.label[0] != '\0';
        int labelW = hasLabel ? textWidth(canvas, hint.label) + 4 : 0;
        int w = keyW + labelW + 12;
        canvas.fillRoundRect(x, FOOTER_Y, w, FOOTER_H, RADIUS_CHIP, color::Chip);
        drawText(canvas, hint.key, x + 6, baseline, color::Accent);
        if (hasLabel) {
            drawText(canvas, hint.label, x + 6 + keyW + 4, baseline, color::Text);
        }
        x += w + 4;
    }
}

static void drawJogIcon(lilka::Canvas& canvas, int cx, int cy, uint16_t fg) {
    const int r = 16; // arrow tip distance from center
    const int a = 7;  // arrow half-width
    canvas.fillTriangle(cx, cy - r, cx - a, cy - r + a, cx + a, cy - r + a, fg);
    canvas.fillTriangle(cx, cy + r, cx - a, cy + r - a, cx + a, cy + r - a, fg);
    canvas.fillTriangle(cx - r, cy, cx - r + a, cy - a, cx - r + a, cy + a, fg);
    canvas.fillTriangle(cx + r, cy, cx + r - a, cy - a, cx + r - a, cy + a, fg);
    canvas.fillRect(cx - 2, cy - r + a, 4, 2 * (r - a), fg);
    canvas.fillRect(cx - r + a, cy - 2, 2 * (r - a), 4, fg);
}

static void drawSdIcon(lilka::Canvas& canvas, int cx, int cy, uint16_t fg, uint16_t bg) {
    const int w = 24, h = 30;
    int x = cx - w / 2, y = cy - h / 2;
    canvas.fillRoundRect(x, y, w, h, 3, fg);
    canvas.fillTriangle(x + w - 9, y - 1, x + w + 1, y - 1, x + w + 1, y + 9, bg); // clipped corner
    for (int i = 0; i < 4; i++) {
        canvas.fillRect(x + 4 + i * 4, y + 4, 2, 7, bg);
    }
}

static void drawGearIcon(lilka::Canvas& canvas, int cx, int cy, uint16_t fg, uint16_t bg) {
    for (int i = 0; i < 8; i++) {
        float angle = i * static_cast<float>(M_PI) / 4.0f;
        canvas.fillCircle(cx + static_cast<int>(lroundf(13 * cosf(angle))),
                          cy + static_cast<int>(lroundf(13 * sinf(angle))), 4, fg);
    }
    canvas.fillCircle(cx, cy, 12, fg);
    canvas.fillCircle(cx, cy, 5, bg);
}

void drawTile(lilka::Canvas& canvas, int x, int y, int w, int h, Icon icon, const char* label, bool selected) {
    uint16_t bg = selected ? color::Accent : color::Surface;
    uint16_t fg = selected ? color::OnAccent : color::Muted;
    canvas.fillRoundRect(x, y, w, h, RADIUS_TILE, bg);

    int cx = x + w / 2;
    int cy = y + h / 2 - 10;
    switch (icon) {
        case Icon::Jog:
            drawJogIcon(canvas, cx, cy, fg);
            break;
        case Icon::Sd:
            drawSdIcon(canvas, cx, cy, fg, bg);
            break;
        case Icon::Settings:
            drawGearIcon(canvas, cx, cy, fg, bg);
            break;
    }

    canvas.setFont(FONT_8x13);
    drawText(canvas, label, cx, y + h - 16, fg, 1);
}

void drawProgress(lilka::Canvas& canvas, int x, int y, int w, int h, int percent) {
    int r = h / 2 < RADIUS_ROW ? h / 2 : RADIUS_ROW;
    canvas.fillRoundRect(x, y, w, h, r, color::Chip);
    int filled = (w * percent) / 100;
    if (filled > 0) {
        if (filled < 2 * r) filled = 2 * r; // keep the rounded ends intact
        canvas.fillRoundRect(x, y, filled, h, r, color::Accent);
    }
}

uint16_t stateBg(Grbl::MachineState state) {
    switch (state) {
        case Grbl::MachineState::Alarm:
        case Grbl::MachineState::Door:
            return color::Danger;
        case Grbl::MachineState::Hold:
            return color::Accent;
        default:
            return color::Ok;
    }
}

uint16_t stateFg(Grbl::MachineState state) {
    switch (state) {
        case Grbl::MachineState::Alarm:
        case Grbl::MachineState::Door:
            return color::OnDanger;
        case Grbl::MachineState::Hold:
            return color::OnAccent;
        default:
            return color::OnOk;
    }
}

const char* stateName(Grbl::MachineState state) {
    return Grbl::machineStates[static_cast<int>(state)];
}

} // namespace ui
