#include "FilePreview.h"

#include "ui/Format.h"
#include "ui/Widgets.h"

// Preview box on the left, info column on the right.
static const int BOX_X = ui::SAFE_X;
static const int BOX_Y = ui::CONTENT_TOP + 2;
static const int BOX_W = 168;
static const int BOX_H = ui::FOOTER_Y - BOX_Y - 8;
static const int BOX_PAD = 8;
static const int INFO_X = BOX_X + BOX_W + 12;

FilePreview::FilePreview(SerialGrblParser& parser, GCodeSender& sender) : grblParser(parser), gcodeSender(sender) {
}

static String fileName(const String& path) {
    return path.substring(path.lastIndexOf('/') + 1);
}

void FilePreview::drawMessage(const String& title, const char* message) {
    lilka::Canvas canvas;
    ui::clear(canvas);
    ui::drawStatusBar(canvas, title.c_str(), nullptr, 0, 0);
    canvas.setFont(FONT_8x13);
    ui::drawText(canvas, message, ui::SCREEN_W / 2, 120, ui::color::Muted, 1);
    ui::drawFooter(canvas, {{"A", "back"}});
    lilka::display.drawCanvas(&canvas);
}

void FilePreview::drawToolpath(lilka::Canvas& canvas, const String& path, const gcode::Bounds& bounds, int x, int y,
                               int w, int h) {
    FILE* file = fopen(String("/sd" + path).c_str(), "r");
    if (!file) {
        return;
    }

    // Fit the drawing into the box, keep the aspect ratio, Y grows upwards like the machine.
    const float innerW = static_cast<float>(w - 2 * BOX_PAD);
    const float innerH = static_cast<float>(h - 2 * BOX_PAD);
    const float bw = bounds.width() > 0.001f ? bounds.width() : 0.001f;
    const float bh = bounds.height() > 0.001f ? bounds.height() : 0.001f;
    const float scale = std::min(innerW / bw, innerH / bh);
    const float offsetX = x + BOX_PAD + (innerW - bounds.width() * scale) / 2;
    const float offsetY = y + BOX_PAD + (innerH - bounds.height() * scale) / 2;
    auto toScreen = [&](gcode::Point p, int16_t& sx, int16_t& sy) {
        sx = static_cast<int16_t>(lroundf(offsetX + (p.x - bounds.minX) * scale));
        sy = static_cast<int16_t>(lroundf(offsetY + (bounds.maxY - p.y) * scale));
    };

    // Origin marker, when the origin is inside the drawing.
    if (bounds.minX <= 0 && bounds.maxX >= 0 && bounds.minY <= 0 && bounds.maxY >= 0) {
        int16_t ox, oy;
        toScreen({0, 0}, ox, oy);
        canvas.drawFastHLine(ox - 4, oy, 9, ui::color::Muted);
        canvas.drawFastVLine(ox, oy - 4, 9, ui::color::Muted);
    }

    gcode::PathParser parser;
    char line[256];
    while (fgets(line, sizeof(line), file)) {
        parser.feed(line, [&](gcode::Point a, gcode::Point b, bool rapid) {
            int16_t x0, y0, x1, y1;
            toScreen(a, x0, y0);
            toScreen(b, x1, y1);
            canvas.drawLine(x0, y0, x1, y1, rapid ? ui::color::Dim : ui::color::Accent);
        });
    }
    fclose(file);
}

void FilePreview::render(const String& path, const GCodeSender::JobInfo& info, bool framing) {
    lilka::Canvas canvas;
    ui::clear(canvas);

    Grbl::MachineState state = grblParser.machineState();
    if (framing) {
        ui::drawStatusBar(canvas, fileName(path).c_str(), "FRAMING", ui::color::Accent, ui::color::OnAccent);
    } else {
        ui::drawStatusBar(canvas, fileName(path).c_str(), ui::stateName(state), ui::stateBg(state),
                          ui::stateFg(state));
    }

    canvas.fillRoundRect(BOX_X, BOX_Y, BOX_W, BOX_H, ui::RADIUS_ROW, ui::color::Surface);
    if (info.all.empty) {
        canvas.setFont(FONT_6x12);
        ui::drawText(canvas, "No XY moves", BOX_X + BOX_W / 2, BOX_Y + BOX_H / 2 + 4, ui::color::Muted, 1);
    } else {
        drawToolpath(canvas, path, info.all, BOX_X, BOX_Y, BOX_W, BOX_H);
    }

    // Info column: label above value.
    const gcode::Bounds& frame = info.frameBounds();
    std::string dims = frame.empty ? std::string("-") : ui::formatDims(frame.width(), frame.height());
    std::string lines = std::to_string(info.lines);
    std::string time = "~" + ui::formatDuration(info.estimateMs / 1000);
    std::string size = ui::formatSize(info.sizeBytes);
    const char* labels[] = {"size, mm", "lines", "time", "file"};
    const char* values[] = {dims.c_str(), lines.c_str(), time.c_str(), size.c_str()};
    for (int i = 0; i < 4; i++) {
        int top = BOX_Y + 14 + i * 42;
        canvas.setFont(FONT_6x12);
        ui::drawText(canvas, labels[i], INFO_X, top, ui::color::Muted);
        canvas.setFont(FONT_8x13);
        ui::drawText(canvas, values[i], INFO_X, top + 17, ui::color::Text);
    }

    ui::drawFooter(canvas, {{"B", "frame"}, {"A", "back"}});
    lilka::display.drawCanvas(&canvas);
}

void FilePreview::show(const String& path) {
    String title = fileName(path);
    drawMessage(title, "Loading...");

    GCodeSender::JobInfo info = gcodeSender.scanFile(path);
    if (!info.opened) {
        drawMessage(title, "Can't open this file");
        while (!lilka::controller.getState().a.justPressed) {
            grblParser.update();
        }
        return;
    }

    render(path, info, false);

    while (true) {
        lilka::State state = lilka::controller.getState();
        if (state.a.justPressed) {
            return;
        }
        if (state.b.justPressed && !info.frameBounds().empty) {
            render(path, info, true);
            gcodeSender.traceFrame(info.frameBounds());
            render(path, info, false);
        }
        grblParser.update();
    }
}
