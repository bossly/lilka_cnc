#ifndef GCODESENDER_H
#define GCODESENDER_H

#include <Arduino.h>
#include <lilka.h>
#include "SerialGrblParser.h"
#include "gcode/Toolpath.h"

typedef struct {
    float x;
    float y;
    float width;
    float height;
} Frame;

class GCodeSender {
public:
    explicit GCodeSender(SerialGrblParser& parser);

    // Program screen for a file on the SD card (path relative to the card root, e.g. "/jobs/logo.nc").
    // Start begins and resumes, B pauses, D stops.
    void sendGCodeFile(const String& path);

    // Trace the bounding frame of the job with the tool raised.
    void drawFrame(const Frame& frame);

    // What a file contains: line count, time estimate and XY extents.
    struct JobInfo {
        bool opened = false;
        int lines = 0;
        uint32_t estimateMs = 0;
        uint32_t sizeBytes = 0;
        gcode::Bounds all;  // every move, rapids included
        gcode::Bounds cuts; // G1/G2/G3 only

        // Area to trace when framing: the cutting moves, or every move if there are none.
        const gcode::Bounds& frameBounds() const {
            return cuts.empty ? all : cuts;
        }
    };

    JobInfo scanFile(const String& path);

    // Soft-reset GRBL and trace the rectangle around `bounds` with the tool raised.
    void traceFrame(const gcode::Bounds& bounds);

    uint32_t estimateCommandTime(const std::string& command);

private:
    enum class Phase { Ready, Running, Paused, Done };

    struct ProgramView {
        String title;
        Phase phase = Phase::Ready;
        int lineCount = 0;
        int totalLines = 0;
        uint32_t elapsedSec = 0;
        uint32_t leftSec = 0;
        size_t errors = 0;
    };

    void drawProgram(const ProgramView& view);
    bool handleJobButtons(ProgramView& view, unsigned long& pausedAt, unsigned long& pausedTotal);

    SerialGrblParser& grblParser;
};

#endif // GCODESENDER_H
