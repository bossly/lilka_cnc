#include "JogControl.h"
#include "ui/Widgets.h"

static const unsigned long KEY_FLASH_MS = 150;

JogControl::JogControl(SerialGrblParser& parser) : grblParser(parser) {
}

void JogControl::show() {
    std::ignore = grblParser.softReset();

    // Start from where the machine reports it is, so the first jog doesn't jump.
    x = grblParser.getWorkCoordinate(Grbl::Axis::X);
    y = grblParser.getWorkCoordinate(Grbl::Axis::Y);
    z = grblParser.getWorkCoordinate(Grbl::Axis::Z);

    while (true) {
        lilka::State state = lilka::controller.getState();

        if (state.up.justPressed) jogAxis(Grbl::Axis::Y, y, step, Key::Up);
        if (state.down.justPressed) jogAxis(Grbl::Axis::Y, y, -step, Key::Down);
        if (state.left.justPressed) jogAxis(Grbl::Axis::X, x, -step, Key::Left);
        if (state.right.justPressed) jogAxis(Grbl::Axis::X, x, step, Key::Right);
        if (state.c.justPressed) jogAxis(Grbl::Axis::Z, z, step, Key::ZUp);
        if (state.d.justPressed) jogAxis(Grbl::Axis::Z, z, -step, Key::ZDown);
        if (state.select.justPressed) step = ui::nextStep(step);
        if (state.a.justPressed) break;

        updateDisplay();
        grblParser.update();
    }
}

void JogControl::jogAxis(Grbl::Axis axis, float& target, float delta, Key key) {
    target += delta;
    std::ignore = grblParser.jog(feedRate, {{axis, target}});
    lastKey = key;
    lastKeyAt = millis();
}

void JogControl::drawAxisRow(lilka::Canvas& canvas, const char* label, uint16_t labelColor, float value,
                             int baseline, bool highlighted) {
    const int left = ui::SAFE_X + 4;
    const int right = 168;
    if (highlighted) {
        canvas.fillRoundRect(left - 4, baseline - 20, right - left + 12, 28, ui::RADIUS_ROW, ui::color::Surface);
    }
    canvas.setFont(FONT_10x20);
    ui::drawText(canvas, label, left + 4, baseline, labelColor);
    ui::drawText(canvas, ui::formatCoord(value).c_str(), right, baseline, ui::color::Text, 2);
}

void JogControl::drawDpad(lilka::Canvas& canvas) {
    const int size = 30;
    const int cx = 222, cy = 92;
    struct Pad {
        Key key;
        int dx, dy;
        const char* label;
    };
    const Pad pads[] = {
        {Key::Up, 0, -1, "Y+"}, {Key::Down, 0, 1, "Y-"}, {Key::Left, -1, 0, "X-"}, {Key::Right, 1, 0, "X+"}};

    bool flashing = millis() - lastKeyAt < KEY_FLASH_MS;
    canvas.setFont(FONT_6x12);
    for (const Pad& pad : pads) {
        int px = cx - size / 2 + pad.dx * (size + 4);
        int py = cy - size / 2 + pad.dy * (size + 4);
        bool lit = flashing && lastKey == pad.key;
        canvas.fillRoundRect(px, py, size, size, ui::RADIUS_CHIP, lit ? ui::color::Accent : ui::color::Chip);
        ui::drawText(canvas, pad.label, px + size / 2, py + size / 2 + 4, lit ? ui::color::OnAccent : ui::color::Text,
                     1);
    }
}

void JogControl::updateDisplay() {
    lilka::Canvas canvas;
    ui::clear(canvas);

    Grbl::MachineState state = grblParser.machineState();
    ui::drawStatusBar(canvas, "JOG", ui::stateName(state), ui::stateBg(state), ui::stateFg(state));

    // Show the position GRBL reports; the jog targets only drive the next move.
    bool flashing = millis() - lastKeyAt < KEY_FLASH_MS;
    bool xLit = flashing && (lastKey == Key::Left || lastKey == Key::Right);
    bool yLit = flashing && (lastKey == Key::Up || lastKey == Key::Down);
    bool zLit = flashing && (lastKey == Key::ZUp || lastKey == Key::ZDown);
    drawAxisRow(canvas, "X", ui::color::AxisX, grblParser.getWorkCoordinate(Grbl::Axis::X), 62, xLit);
    drawAxisRow(canvas, "Y", ui::color::AxisY, grblParser.getWorkCoordinate(Grbl::Axis::Y), 98, yLit);
    drawAxisRow(canvas, "Z", ui::color::AxisZ, grblParser.getWorkCoordinate(Grbl::Axis::Z), 134, zLit);

    drawDpad(canvas);

    // Step pills and feed rate
    const int pillY = 160, pillH = 20;
    bool coarse = ui::isCoarse(step);
    int px = ui::SAFE_X + 4;
    px += ui::drawPill(canvas, px, pillY, pillH, "COARSE 10", coarse ? ui::color::Accent : ui::color::Chip,
                       coarse ? ui::color::OnAccent : ui::color::Dim) +
          6;
    px += ui::drawPill(canvas, px, pillY, pillH, "FINE 0.1", coarse ? ui::color::Chip : ui::color::Accent,
                       coarse ? ui::color::Dim : ui::color::OnAccent) +
          10;
    String feed = "F" + String(feedRate);
    ui::drawText(canvas, feed.c_str(), px, pillY + pillH / 2 + 4, ui::color::Muted);

    ui::drawFooter(canvas, {{"C", "Z+"}, {"D", "Z-"}, {"SEL", "step"}, {"A", "back"}});
    lilka::display.drawCanvas(&canvas);
}
