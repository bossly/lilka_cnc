#include "GCodeSender.h"
#include <cmath>

#include "ui/Format.h"
#include "ui/Widgets.h"

// Constructor to initialize with the GRBL parser
GCodeSender::GCodeSender(SerialGrblParser& parser) : grblParser(parser) {
}

uint32_t GCodeSender::estimateCommandTime(const std::string& command) {
    uint32_t baseTime = 100; // Base time in milliseconds for any command

    // Parse G-code command
    if (command.find("G0") != std::string::npos || command.find("G1") != std::string::npos) {
        float feedRate = 0;
        size_t fPos = command.find('F');
        if (fPos != std::string::npos) {
            // Extract feed rate value after F
            feedRate = atof(command.c_str() + fPos + 1);
        } else {
            feedRate = grblParser.getCurrentFeedRate();
        }

        // If no feed rate found or it's 0, use a default
        if (feedRate <= 0) feedRate = 1000;

        // Estimate movement distance (simplified)
        float x = 0, y = 0;
        size_t xPos = command.find('X');
        size_t yPos = command.find('Y');

        if (xPos != std::string::npos) x = abs(atof(command.c_str() + xPos + 1));
        if (yPos != std::string::npos) y = abs(atof(command.c_str() + yPos + 1));

        // Calculate diagonal distance
        float distance = sqrt(x * x + y * y);

        // Calculate time in milliseconds: (distance / feedrate) * 60000
        // feedrate is in mm/min, so multiply by 60000 to get ms
        if (distance > 0) {
            return baseTime + (uint32_t)((distance / feedRate) * 60000);
        }
    }

    return baseTime; // Return base time for non-movement commands
}

void GCodeSender::drawFrame(const Frame& frame) {
    int speed = 2000;
    int safeHeight = 5;

    // Move to the starting position
    bool ok = grblParser.linearInterpolationPositioning(
        speed,
        {std::make_pair(Grbl::Axis::X, frame.x),
         std::make_pair(Grbl::Axis::Y, frame.y),
         std::make_pair(Grbl::Axis::Z, safeHeight)}
    );

    // Move to the top right corner
    ok = grblParser.linearInterpolationPositioning(
        speed,
        {std::make_pair(Grbl::Axis::X, frame.x + frame.width),
         std::make_pair(Grbl::Axis::Y, frame.y),
         std::make_pair(Grbl::Axis::Z, safeHeight)}
    );

    // Move to the bottom right corner
    ok = grblParser.linearInterpolationPositioning(
        speed,
        {std::make_pair(Grbl::Axis::X, frame.x + frame.width),
         std::make_pair(Grbl::Axis::Y, frame.y + frame.height),
         std::make_pair(Grbl::Axis::Z, safeHeight)}
    );

    // Move to the bottom left corner
    ok = grblParser.linearInterpolationPositioning(
        speed,
        {std::make_pair(Grbl::Axis::X, frame.x),
         std::make_pair(Grbl::Axis::Y, frame.y + frame.height),
         std::make_pair(Grbl::Axis::Z, safeHeight)}
    );

    // Move back to the starting position
    ok = grblParser.linearInterpolationPositioning(
        speed,
        {std::make_pair(Grbl::Axis::X, frame.x),
         std::make_pair(Grbl::Axis::Y, frame.y),
         std::make_pair(Grbl::Axis::Z, safeHeight)}
    );
}

static bool isCommandLine(const char* line) {
    return line[0] != ';' && line[0] != '\0' && line[0] != '\n' && line[0] != '\r';
}

GCodeSender::JobInfo GCodeSender::scanFile(const String& path) {
    JobInfo info;
    FILE* file = fopen(String("/sd" + path).c_str(), "r");
    if (!file) {
        return info;
    }
    info.opened = true;

    gcode::PathParser parser;
    char line[256];
    while (fgets(line, sizeof(line), file)) {
        if (!isCommandLine(line)) continue;
        info.lines++;
        info.estimateMs += estimateCommandTime(line);
        parser.feed(line, [&info](gcode::Point a, gcode::Point b, bool rapid) {
            info.all.add(a);
            info.all.add(b);
            if (!rapid) {
                info.cuts.add(a);
                info.cuts.add(b);
            }
        });
    }
    info.sizeBytes = static_cast<uint32_t>(ftell(file));
    fclose(file);
    return info;
}

void GCodeSender::traceFrame(const gcode::Bounds& bounds) {
    if (bounds.empty) {
        return;
    }
    if (grblParser.softReset()) {
        delay(1000); // Wait for GRBL to reset
    }
    drawFrame({bounds.minX, bounds.minY, bounds.width(), bounds.height()});
}

void GCodeSender::drawProgram(const ProgramView& view) {
    lilka::Canvas canvas;
    ui::clear(canvas);

    Grbl::MachineState machine = grblParser.machineState();
    const char* pill;
    uint16_t pillBg, pillFg;
    switch (view.phase) {
        case Phase::Ready:
            pill = "READY";
            pillBg = ui::color::Chip;
            pillFg = ui::color::Muted;
            break;
        case Phase::Paused:
            pill = "HOLD";
            pillBg = ui::color::Accent;
            pillFg = ui::color::OnAccent;
            break;
        case Phase::Done:
            pill = "DONE";
            pillBg = ui::color::Ok;
            pillFg = ui::color::OnOk;
            break;
        default:
            pill = ui::stateName(machine);
            pillBg = ui::stateBg(machine);
            pillFg = ui::stateFg(machine);
            break;
    }
    ui::drawStatusBar(canvas, view.title.c_str(), pill, pillBg, pillFg);

    // Big percentage, centered: digits in a large font, "%" in a smaller one.
    int percent = ui::percentDone(view.lineCount, view.totalLines);
    String digits = String(percent);
    canvas.setFont(u8g2_font_logisoso32_tn);
    int digitsW = ui::textWidth(canvas, digits.c_str());
    canvas.setFont(FONT_10x20);
    int signW = ui::textWidth(canvas, "%");
    int left = (ui::SCREEN_W - digitsW - signW - 4) / 2;
    canvas.setFont(u8g2_font_logisoso32_tn);
    ui::drawText(canvas, digits.c_str(), left, 82, ui::color::Accent);
    canvas.setFont(FONT_10x20);
    ui::drawText(canvas, "%", left + digitsW + 4, 82, ui::color::Accent);

    ui::drawProgress(canvas, ui::SAFE_X + 8, 96, ui::SCREEN_W - 2 * ui::SAFE_X - 16, 16, percent);

    // Three columns: elapsed, left, line
    std::string elapsed = ui::formatDuration(view.elapsedSec);
    std::string remaining = ui::formatDuration(view.leftSec);
    String line = String(view.lineCount) + "/" + String(view.totalLines);
    const char* labels[] = {"elapsed", "left", "line"};
    const char* values[] = {elapsed.c_str(), remaining.c_str(), line.c_str()};
    const int colW = (ui::SCREEN_W - 2 * ui::SAFE_X) / 3;
    for (int i = 0; i < 3; i++) {
        int cx = ui::SAFE_X + colW * i + colW / 2;
        canvas.setFont(FONT_6x12);
        ui::drawText(canvas, labels[i], cx, 136, ui::color::Muted, 1);
        canvas.setFont(FONT_9x15);
        ui::drawText(canvas, values[i], cx, 156, ui::color::Text, 1);
    }

    if (view.errors > 0) {
        String errors = String(view.errors) + (view.errors == 1 ? " error" : " errors");
        canvas.setFont(FONT_6x12);
        ui::drawText(canvas, errors.c_str(), ui::SCREEN_W / 2, 190, ui::color::Danger, 1);
    }

    switch (view.phase) {
        case Phase::Ready:
            ui::drawFooter(canvas, {{"START", "go"}, {"B", "frame"}, {"A", "back"}});
            break;
        case Phase::Running:
            ui::drawFooter(canvas, {{"START", "go"}, {"B", "pause"}, {"D", "stop"}});
            break;
        case Phase::Paused:
            ui::drawFooter(canvas, {{"START", "resume"}, {"D", "stop"}});
            break;
        case Phase::Done:
            ui::drawFooter(canvas, {{"A", "back"}});
            break;
    }

    lilka::display.drawCanvas(&canvas);
}

// Handle B (pause), Start (resume) and D (stop) while a job runs. Returns false when the job was stopped.
bool GCodeSender::handleJobButtons(ProgramView& view, unsigned long& pausedAt, unsigned long& pausedTotal) {
    lilka::State state = lilka::controller.getState();
    if (state.d.justPressed) {
        std::ignore = grblParser.softReset();
        return false;
    }
    if (view.phase == Phase::Running && state.b.justPressed) {
        std::ignore = grblParser.pause();
        view.phase = Phase::Paused;
        pausedAt = millis();
    } else if (view.phase == Phase::Paused && state.start.justPressed) {
        std::ignore = grblParser.resume();
        view.phase = Phase::Running;
        pausedTotal += millis() - pausedAt;
    }
    return true;
}

void GCodeSender::sendGCodeFile(const String& path) {
    FILE* file = fopen(String("/sd" + path).c_str(), "r");
    if (!file) {
        Serial.printf("Cannot open file: %s\n", path.c_str());
        return;
    }

    ProgramView view;
    view.title = path.substring(path.lastIndexOf('/') + 1);

    JobInfo info = scanFile(path);
    view.totalLines = info.lines;
    const uint32_t totalTimeMs = info.estimateMs;
    view.leftSec = totalTimeMs / 1000;
    char line[256];

    // Ready: wait for Start; B traces the frame, A goes back to the file list.
    while (true) {
        lilka::State state = lilka::controller.getState();
        if (state.a.justPressed) {
            fclose(file);
            return;
        }
        if (state.b.justPressed) {
            traceFrame(info.frameBounds());
        }
        if (state.start.justPressed) break;
        grblParser.update();
        drawProgram(view);
    }

    if (grblParser.softReset()) {
        delay(1000); // Wait for GRBL to reset
    }

    grblParser.onResponseAboutToBeProcessed = [&view](std::string response) {
        if (response.find("error") != std::string::npos) view.errors++;
    };

    view.phase = Phase::Running;
    const unsigned long startedAt = millis();
    unsigned long pausedAt = 0, pausedTotal = 0;
    uint32_t sentTimeMs = 0;
    bool stopped = false;
    bool fileDone = false;
    unsigned long fileDoneAt = 0;

    auto refresh = [&]() {
        unsigned long now = view.phase == Phase::Paused ? pausedAt : millis();
        view.elapsedSec = (now - startedAt - pausedTotal) / 1000;
        view.leftSec = totalTimeMs > sentTimeMs ? (totalTimeMs - sentTimeMs) / 1000 : 0;
        drawProgram(view);
    };

    // Stream the file, then wait for GRBL to finish the buffered moves.
    while (!stopped) {
        if (!handleJobButtons(view, pausedAt, pausedTotal)) {
            stopped = true;
            break;
        }

        if (view.phase == Phase::Running && !fileDone) {
            if (!fgets(line, sizeof(line), file)) {
                fileDone = true;
                fileDoneAt = millis();
            } else if (isCommandLine(line)) {
                std::string command = line;
                if (!grblParser.sendCommandExpectingOk(command)) {
                    delay(100); // GRBL buffer full, give it a moment
                }
                view.lineCount++;
                sentTimeMs += estimateCommandTime(command);
            }
        } else {
            grblParser.update();
            // Give GRBL a couple of status reports before trusting "Idle" as finished.
            if (fileDone && view.phase == Phase::Running && millis() - fileDoneAt > 1500 &&
                grblParser.machineState() == Grbl::MachineState::Idle) {
                break; // all moves executed
            }
        }
        refresh();
    }

    fclose(file);
    grblParser.onResponseAboutToBeProcessed = nullptr;

    if (stopped) {
        return; // back to the file list
    }

    view.phase = Phase::Done;
    while (true) {
        lilka::State state = lilka::controller.getState();
        if (state.a.justPressed || state.b.justPressed) break;
        grblParser.update();
        drawProgram(view);
    }
}
