#ifndef FILEPREVIEW_H
#define FILEPREVIEW_H

#include <Arduino.h>
#include <lilka.h>
#include "GCodeSender.h"

// Preview of a G-code file: toolpath drawing and job info. B traces the frame, A goes back.
class FilePreview {
public:
    FilePreview(SerialGrblParser& parser, GCodeSender& sender);

    void show(const String& path);

private:
    void render(const String& path, const GCodeSender::JobInfo& info, bool framing);
    void drawToolpath(lilka::Canvas& canvas, const String& path, const gcode::Bounds& bounds, int x, int y, int w,
                      int h);
    void drawMessage(const String& title, const char* message);

    SerialGrblParser& grblParser;
    GCodeSender& gcodeSender;
};

#endif // FILEPREVIEW_H
