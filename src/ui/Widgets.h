#ifndef UI_WIDGETS_H
#define UI_WIDGETS_H

#include <lilka.h>
#include <GrblConstants.h>
#include <initializer_list>

#include "Theme.h"

namespace ui {

struct Hint {
    const char* key;
    const char* label; // may be empty for key-only chips
};

enum class Icon { Jog, Sd, Settings };

// Fill the canvas with the background color.
void clear(lilka::Canvas& canvas);

// Pixel width of `text` in the current font.
int textWidth(lilka::Canvas& canvas, const char* text);

// Print `text` at a baseline; align: 0 = left edge at x, 1 = centered on x, 2 = right edge at x.
void drawText(lilka::Canvas& canvas, const char* text, int x, int baseline, uint16_t color, int align = 0);

// Top row: muted title on the left, a colored state pill on the right.
void drawStatusBar(lilka::Canvas& canvas, const char* title, const char* state, uint16_t stateBg, uint16_t stateFg);

// Bottom row of rounded chips, amber key followed by its label.
void drawFooter(lilka::Canvas& canvas, std::initializer_list<Hint> hints);

// Rounded pill with centered text; returns its width.
int drawPill(lilka::Canvas& canvas, int x, int y, int h, const char* text, uint16_t bg, uint16_t fg);

// Large home tile with an icon and a label.
void drawTile(lilka::Canvas& canvas, int x, int y, int w, int h, Icon icon, const char* label, bool selected);

// Rounded progress bar, 0..100.
void drawProgress(lilka::Canvas& canvas, int x, int y, int w, int h, int percent);

// Colors for a GRBL machine state pill.
uint16_t stateBg(Grbl::MachineState state);
uint16_t stateFg(Grbl::MachineState state);
const char* stateName(Grbl::MachineState state);

} // namespace ui

#endif // UI_WIDGETS_H
