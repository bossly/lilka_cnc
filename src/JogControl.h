#ifndef JOGCONTROL_H
#define JOGCONTROL_H

#include <lilka.h>
#include "SerialGrblParser.h"
#include "ui/Format.h"

class JogControl {
public:
    explicit JogControl(SerialGrblParser& parser);

    // Jog screen: d-pad moves X/Y, C/D move Z, Select toggles the step, A goes back.
    void show();

private:
    enum class Key { None, Up, Down, Left, Right, ZUp, ZDown };

    void jogAxis(Grbl::Axis axis, float& target, float delta, Key key);
    void updateDisplay();
    void drawAxisRow(lilka::Canvas& canvas, const char* label, uint16_t labelColor, float value, int baseline,
                     bool highlighted);
    void drawDpad(lilka::Canvas& canvas);

    SerialGrblParser& grblParser;

    float x = 0, y = 0, z = 0; // jog targets in work coordinates
    int feedRate = 1000;       // mm/min
    float step = ui::STEP_COARSE;

    Key lastKey = Key::None;
    unsigned long lastKeyAt = 0;
};

#endif // JOGCONTROL_H
