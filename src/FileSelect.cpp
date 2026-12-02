#include "FileSelect.h"

#include <algorithm>
#include <SD.h>

#include "ui/Format.h"
#include "ui/Widgets.h"

static const int LIST_TOP = ui::CONTENT_TOP + 6;
static const int ROW_H = 24;
static const int VISIBLE_ROWS = 7;

FileSelect::FileSelect(SerialGrblParser& parser) : gcodeSender(parser), preview(parser, gcodeSender) {
}

String FileSelect::joinPath(const String& dir, const String& name) {
    return dir == "/" ? "/" + name : dir + "/" + name;
}

String FileSelect::parentPath(const String& path) {
    String clean = path;
    if (clean.length() > 1 && clean.endsWith("/")) {
        clean.remove(clean.length() - 1);
    }
    int lastSlash = clean.lastIndexOf('/');
    return lastSlash <= 0 ? String("/") : clean.substring(0, lastSlash);
}

std::vector<FileSelect::Row> FileSelect::loadRows(const String& path) {
    std::vector<Row> rows;
    size_t count = lilka::fileutils.getEntryCount(&SD, path.c_str());
    if (count == 0) {
        return rows;
    }

    std::vector<lilka::Entry> entries(count);
    lilka::fileutils.listDir(&SD, path.c_str(), entries.data());

    for (const lilka::Entry& entry : entries) {
        if (entry.name.length() == 0 || entry.name.startsWith(".")) {
            continue; // hide dotfiles
        }
        Row row = {entry.name, entry.type == lilka::EntryType::ENT_DIRECTORY, 0, false};
        if (!row.isDir) {
            File file = SD.open(joinPath(path, entry.name));
            if (file) {
                row.size = file.size();
                file.close();
            }
            row.runnable = ui::isGCodeFile(entry.name.c_str());
        }
        rows.push_back(row);
    }

    // Folders first, then files, each alphabetically.
    std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
        if (a.isDir != b.isDir) return a.isDir;
        return a.name.compareTo(b.name) < 0;
    });
    return rows;
}

static void drawFolderGlyph(lilka::Canvas& canvas, int x, int y, uint16_t color) {
    canvas.fillRoundRect(x, y + 2, 14, 10, 2, color);
    canvas.fillRoundRect(x, y, 6, 4, 1, color);
}

void FileSelect::draw(const String& path, const std::vector<Row>& rows, int cursor, int scroll) {
    lilka::Canvas canvas;
    ui::clear(canvas);

    String title = path;
    if (title.length() > 26) {
        title = "..." + title.substring(title.length() - 23);
    }
    String counter = rows.empty() ? String("empty") : String(cursor + 1) + " of " + String(rows.size());
    ui::drawStatusBar(canvas, title.c_str(), counter.c_str(), ui::color::Chip, ui::color::Muted);

    if (rows.empty()) {
        canvas.setFont(FONT_8x13);
        ui::drawText(canvas, "No files here", ui::SCREEN_W / 2, 110, ui::color::Muted, 1);
    }

    const int left = ui::SAFE_X;
    const int width = ui::SCREEN_W - 2 * ui::SAFE_X;
    for (int i = 0; i < VISIBLE_ROWS && scroll + i < static_cast<int>(rows.size()); i++) {
        int index = scroll + i;
        const Row& row = rows[index];
        int y = LIST_TOP + i * ROW_H;
        int baseline = y + ROW_H / 2 + 5;
        bool isCursor = index == cursor;

        uint16_t fg = row.isDir ? ui::color::Folder : (row.runnable ? ui::color::Text : ui::color::Dim);
        uint16_t meta = ui::color::Muted;
        if (isCursor) {
            canvas.fillRoundRect(left, y + 1, width, ROW_H - 2, ui::RADIUS_ROW, ui::color::Accent);
            fg = ui::color::OnAccent;
            meta = ui::color::OnAccent;
        }

        if (row.isDir) {
            drawFolderGlyph(canvas, left + 10, y + 6, fg);
        }

        String name = row.name;
        if (name.length() > 20) {
            name = name.substring(0, 19) + "~";
        }
        canvas.setFont(FONT_8x13);
        ui::drawText(canvas, name.c_str(), left + 30, baseline, fg);

        canvas.setFont(FONT_6x12);
        std::string size = row.isDir ? std::string("dir") : ui::formatSize(row.size);
        ui::drawText(canvas, size.c_str(), left + width - 10, baseline - 1, meta, 2);
    }

    ui::drawFooter(canvas, {{"UP/DN", ""}, {"B", "open"}, {"START", "run"}, {"A", "back"}});
    lilka::display.drawCanvas(&canvas);
}

void FileSelect::show() {
    String path = "/";
    std::vector<Row> rows = loadRows(path);
    int cursor = 0;
    int scroll = 0;

    while (true) {
        lilka::State state = lilka::controller.getState();
        int count = static_cast<int>(rows.size());

        if (state.up.justPressed && cursor > 0) cursor--;
        if (state.down.justPressed && cursor < count - 1) cursor++;

        // B opens the focused folder, or the preview of a G-code file.
        if (state.b.justPressed && count > 0) {
            if (rows[cursor].isDir) {
                path = joinPath(path, rows[cursor].name);
                rows = loadRows(path);
                cursor = scroll = 0;
                continue;
            }
            if (rows[cursor].runnable) {
                preview.show(joinPath(path, rows[cursor].name));
                continue;
            }
        }

        if (state.start.justPressed && count > 0 && rows[cursor].runnable) {
            gcodeSender.sendGCodeFile(joinPath(path, rows[cursor].name));
            continue;
        }

        if (state.a.justPressed) {
            if (path == "/") {
                return; // back to Home
            }
            path = parentPath(path);
            rows = loadRows(path);
            cursor = scroll = 0;
            continue;
        }

        if (cursor < scroll) scroll = cursor;
        if (cursor >= scroll + VISIBLE_ROWS) scroll = cursor - VISIBLE_ROWS + 1;

        draw(path, rows, cursor, scroll);
    }
}
