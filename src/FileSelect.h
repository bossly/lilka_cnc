#ifndef FILESELECT_H
#define FILESELECT_H

#include <Arduino.h>
#include <lilka.h>
#include <vector>
#include "GCodeSender.h"
#include "FilePreview.h"

class FileSelect {
public:
    explicit FileSelect(SerialGrblParser& parser);

    // SD browser: Up/Down move focus, B opens a folder or previews a G-code file, Start runs the focused file,
    // A goes up or back.
    void show();

private:
    struct Row {
        String name;
        bool isDir;
        uint32_t size;
        bool runnable;
    };

    std::vector<Row> loadRows(const String& path);
    void draw(const String& path, const std::vector<Row>& rows, int cursor, int scroll);

    static String joinPath(const String& dir, const String& name);
    static String parentPath(const String& path);

    GCodeSender gcodeSender;
    FilePreview preview; // declared after gcodeSender: it keeps a reference to it
};

#endif // FILESELECT_H
