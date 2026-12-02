#include <Arduino.h>
#include <lilka.h>
#include "SerialGrblParser.h"
#include "cnc_splash.h"
#include "GCodeSender.h"
#include "FileSelect.h"
#include "JogControl.h"
#include "ui/Format.h"
#include "ui/Widgets.h"

#define PIN_RX     44
#define PIN_TX     43
#define GRBL_BAUD  115200
#define DEBUG      1

#define GrblSerial Serial2

SerialGrblParser grblParser(GrblSerial);
FileSelect fileSelector(grblParser);
JogControl jogControl(grblParser);

static unsigned long startTime = 0; // Start time for command timestamping

std::string grblVersion = "Unknown"; // Store parsed version

void setup() {
    lilka::display.setSplash(cnc_splash, cnc_splash_length);
    lilka::begin();

    Serial.begin(9600);
    GrblSerial.begin(GRBL_BAUD, SERIAL_8N1, PIN_RX, PIN_TX);
    startTime = millis();

    // grblParser.onGCodeAboutToBeSent = [](std::string command) {
    //     // Add command to list
    //     unsigned long timestamp = millis() - startTime;
    //     commandList.push_back(std::to_string(timestamp) + ": " + command);
    //     // Serial.printf("Sending command: %s\n", command.c_str());
    // };

    grblParser.onResponseAboutToBeProcessed = [](std::string response) {
        // Serial.printf("Got response: %s\n", response.c_str());
        // add command to list
        // unsigned long timestamp = millis() - startTime;
        // commandList.push_back(std::to_string(timestamp) + ": " + response);

        // Parse [VER:1.1h.20190830:]
        size_t verStart = response.find("[VER:");
        if (verStart != std::string::npos) {
            size_t verEnd = response.find(":", verStart + 5);
            if (verEnd != std::string::npos) {
                std::string verStr = response.substr(verStart + 5, verEnd - (verStart + 5));
                // Extract only the version part before the first dot after 1.1h
                size_t dotPos = verStr.find('.', 4); // after "1.1h"
                if (dotPos != std::string::npos) {
                    grblVersion = "grbl " + verStr.substr(0, dotPos);
                } else {
                    grblVersion = "grbl " + verStr;
                }
            }
        }
    };

    std::ignore = grblParser.softReset(); // Reset GRBL on startup
}

static const ui::Icon HOME_ICONS[] = {ui::Icon::Jog, ui::Icon::Sd, ui::Icon::Settings};
static const char* HOME_LABELS[] = {"Jog", "SD", "Settings"};
static const int HOME_TILE_COUNT = 3;
static int homeIndex = 0;

static void drawHome(lilka::Canvas& canvas) {
    ui::clear(canvas);
    Grbl::MachineState state = grblParser.machineState();
    ui::drawStatusBar(canvas, grblVersion.c_str(), ui::stateName(state), ui::stateBg(state), ui::stateFg(state));

    const int gap = 8;
    const int tileW = (ui::SCREEN_W - 2 * ui::SAFE_X - (HOME_TILE_COUNT - 1) * gap) / HOME_TILE_COUNT;
    const int tileH = 120;
    const int tileY = ui::CONTENT_TOP + 14;
    for (int i = 0; i < HOME_TILE_COUNT; i++) {
        int x = ui::SAFE_X + i * (tileW + gap);
        ui::drawTile(canvas, x, tileY, tileW, tileH, HOME_ICONS[i], HOME_LABELS[i], i == homeIndex);
    }

    std::string position = "X " + ui::formatCoord(grblParser.getWorkCoordinate(Grbl::Axis::X)) + "   Y " +
                           ui::formatCoord(grblParser.getWorkCoordinate(Grbl::Axis::Y)) + "   Z " +
                           ui::formatCoord(grblParser.getWorkCoordinate(Grbl::Axis::Z));
    canvas.setFont(FONT_6x12);
    ui::drawText(canvas, position.c_str(), ui::SCREEN_W / 2, tileY + tileH + 26, ui::color::Muted, 1);

    ui::drawFooter(canvas, {{"<>", "select"}, {"B", "open"}});
    lilka::display.drawCanvas(&canvas);
}

static void showSettings() {
    lilka::Canvas canvas;
    while (true) {
        lilka::State state = lilka::controller.getState();
        if (state.a.justPressed) {
            return;
        }
        ui::clear(canvas);
        ui::drawStatusBar(canvas, "SETTINGS", nullptr, 0, 0);
        canvas.setFont(FONT_8x13);
        ui::drawText(canvas, "Coming soon", ui::SCREEN_W / 2, 120, ui::color::Muted, 1);
        ui::drawFooter(canvas, {{"A", "back"}});
        lilka::display.drawCanvas(&canvas);
        grblParser.update();
    }
}

void loop() {
    lilka::Canvas canvas;

    bool ok = grblParser.sendCommandExpectingOk(Grbl::Command::ViewBuildInfo);
    if (!ok) {
        grblVersion = "Unknown"; // Reset version if command fails
    }

    while (true) {
        lilka::State state = lilka::controller.getState();
        if (state.left.justPressed) {
            homeIndex = (homeIndex + HOME_TILE_COUNT - 1) % HOME_TILE_COUNT;
        }
        if (state.right.justPressed) {
            homeIndex = (homeIndex + 1) % HOME_TILE_COUNT;
        }
        if (state.b.justPressed || state.select.justPressed) {
            break;
        }
        grblParser.update();
        drawHome(canvas);
    }

    if (homeIndex == 0) {
        jogControl.show();
    } else if (homeIndex == 1) {
        fileSelector.show();
    } else {
        showSettings();
    }
}
