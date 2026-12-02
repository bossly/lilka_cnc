#ifndef GCODE_TOOLPATH_H
#define GCODE_TOOLPATH_H

// Minimal XY toolpath parser for previews and framing. Pure C++, no Arduino dependency.
// Understands G0/G1/G2/G3 (modal), G90/G91, G20/G21, I/J arcs, () and ; comments.

#include <cctype>
#include <cmath>
#include <cstdlib>

namespace gcode {

// Plain aggregate (no member initializers) so {x, y} works with the ESP32 C++11 toolchain.
struct Point {
    float x;
    float y;
};

struct Bounds {
    float minX = 0, minY = 0, maxX = 0, maxY = 0;
    bool empty = true;

    void add(Point p) {
        if (empty) {
            minX = maxX = p.x;
            minY = maxY = p.y;
            empty = false;
            return;
        }
        if (p.x < minX) minX = p.x;
        if (p.x > maxX) maxX = p.x;
        if (p.y < minY) minY = p.y;
        if (p.y > maxY) maxY = p.y;
    }

    float width() const {
        return empty ? 0 : maxX - minX;
    }
    float height() const {
        return empty ? 0 : maxY - minY;
    }
};

class PathParser {
public:
    // Parse one line; calls onSegment(Point from, Point to, bool rapid) for every straight piece it moves.
    // Arcs are split into short straight pieces.
    template <typename F>
    void feed(const char* line, F&& onSegment) {
        Words w;
        if (!parseWords(line, w)) return;

        for (int i = 0; i < w.gCount; i++) {
            float g = w.g[i];
            if (isCode(g, 0)) motion = 0;
            else if (isCode(g, 1)) motion = 1;
            else if (isCode(g, 2)) motion = 2;
            else if (isCode(g, 3)) motion = 3;
            else if (isCode(g, 90)) absolute = true;
            else if (isCode(g, 91)) absolute = false;
            else if (isCode(g, 20)) scale = 25.4f;
            else if (isCode(g, 21)) scale = 1.0f;
            else if (isCode(g, 4) || isCode(g, 10) || isCode(g, 28) || isCode(g, 30) || isCode(g, 53) ||
                     isCode(g, 92)) {
                return; // non-modal commands whose X/Y are not a regular move
            }
        }

        if (!w.hasX && !w.hasY) return;

        Point target = pos;
        if (absolute) {
            if (w.hasX) target.x = w.x * scale;
            if (w.hasY) target.y = w.y * scale;
        } else {
            if (w.hasX) target.x += w.x * scale;
            if (w.hasY) target.y += w.y * scale;
        }

        if ((motion == 2 || motion == 3) && (w.hasI || w.hasJ)) {
            Point center = {pos.x + w.i * scale, pos.y + w.j * scale};
            emitArc(center, target, motion == 2, onSegment);
        } else {
            onSegment(pos, target, motion == 0);
        }
        pos = target;
    }

    Point position() const {
        return pos;
    }

private:
    static constexpr int MAX_G = 4;
    static constexpr float PI_F = 3.14159265358979f;

    struct Words {
        float g[MAX_G];
        int gCount = 0;
        bool hasX = false, hasY = false, hasI = false, hasJ = false;
        float x = 0, y = 0, i = 0, j = 0;
    };

    static bool isCode(float value, int code) {
        return std::fabs(value - static_cast<float>(code)) < 0.001f;
    }

    // Returns false when the line has no words at all.
    static bool parseWords(const char* p, Words& w) {
        bool any = false;
        while (*p) {
            char c = *p;
            if (c == ';') break;
            if (c == '(') {
                while (*p && *p != ')') p++;
                if (*p) p++;
                continue;
            }
            if (!std::isalpha(static_cast<unsigned char>(c))) {
                p++;
                continue;
            }
            char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            char* end = nullptr;
            float value = std::strtof(p + 1, &end);
            if (end == p + 1) {
                p++;
                continue; // letter without a number
            }
            p = end;
            any = true;
            switch (letter) {
                case 'G':
                    if (w.gCount < MAX_G) w.g[w.gCount++] = value;
                    break;
                case 'X':
                    w.hasX = true;
                    w.x = value;
                    break;
                case 'Y':
                    w.hasY = true;
                    w.y = value;
                    break;
                case 'I':
                    w.hasI = true;
                    w.i = value;
                    break;
                case 'J':
                    w.hasJ = true;
                    w.j = value;
                    break;
                default:
                    break;
            }
        }
        return any;
    }

    template <typename F>
    void emitArc(Point center, Point target, bool clockwise, F&& onSegment) {
        float radius = std::hypot(pos.x - center.x, pos.y - center.y);
        float a0 = std::atan2(pos.y - center.y, pos.x - center.x);
        float a1 = std::atan2(target.y - center.y, target.x - center.x);
        float sweep = a1 - a0;
        if (clockwise) {
            if (sweep >= -1e-6f) sweep -= 2 * PI_F; // equal angles mean a full circle
        } else {
            if (sweep <= 1e-6f) sweep += 2 * PI_F;
        }
        int steps = static_cast<int>(std::ceil(std::fabs(sweep) / (PI_F / 16)));
        if (steps < 1) steps = 1;

        Point from = pos;
        for (int s = 1; s <= steps; s++) {
            Point to;
            if (s == steps) {
                to = target;
            } else {
                float a = a0 + sweep * static_cast<float>(s) / static_cast<float>(steps);
                to = {center.x + radius * std::cos(a), center.y + radius * std::sin(a)};
            }
            onSegment(from, to, false);
            from = to;
        }
    }

    Point pos{0, 0};
    int motion = 0;
    bool absolute = true;
    float scale = 1.0f;
};

} // namespace gcode

#endif // GCODE_TOOLPATH_H
