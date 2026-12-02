#ifndef UI_FORMAT_H
#define UI_FORMAT_H

// Pure formatting helpers with no Arduino dependency, so they can be unit-tested natively.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

namespace ui {

constexpr float STEP_COARSE = 10.0f;
constexpr float STEP_FINE = 0.1f;

// Coordinate with two decimals; never prints "-0.00".
inline std::string formatCoord(float value) {
    float rounded = std::round(value * 100.0f) / 100.0f;
    if (rounded == 0.0f) {
        rounded = 0.0f; // drop the sign of negative zero
    }
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%.2f", rounded);
    return buffer;
}

// "MM:SS" below one hour, "H:MM:SS" from one hour on.
inline std::string formatDuration(uint32_t seconds) {
    uint32_t hours = seconds / 3600;
    uint32_t minutes = (seconds % 3600) / 60;
    uint32_t secs = seconds % 60;
    char buffer[16];
    if (hours > 0) {
        snprintf(buffer, sizeof(buffer), "%u:%02u:%02u", (unsigned)hours, (unsigned)minutes, (unsigned)secs);
    } else {
        snprintf(buffer, sizeof(buffer), "%02u:%02u", (unsigned)minutes, (unsigned)secs);
    }
    return buffer;
}

// Toggle between the coarse and fine jog step.
inline float nextStep(float current) {
    return current >= STEP_COARSE ? STEP_FINE : STEP_COARSE;
}

inline bool isCoarse(float step) {
    return step >= STEP_COARSE;
}

// Whole-number progress, clamped to 0..100. Zero total counts as 0%.
inline int percentDone(int done, int total) {
    if (total <= 0 || done <= 0) return 0;
    if (done >= total) return 100;
    return static_cast<int>((static_cast<int64_t>(done) * 100) / total);
}

// File size for the list: "512 B", "48 KB", "1.2 MB".
inline std::string formatSize(uint32_t bytes) {
    char buffer[16];
    if (bytes < 1024) {
        snprintf(buffer, sizeof(buffer), "%u B", (unsigned)bytes);
    } else if (bytes < 1024u * 1024u) {
        snprintf(buffer, sizeof(buffer), "%u KB", (unsigned)((bytes + 512) / 1024));
    } else {
        snprintf(buffer, sizeof(buffer), "%.1f MB", bytes / (1024.0 * 1024.0));
    }
    return buffer;
}

// Work area size in mm for the preview: "40x30", "2.5x1.2" (one decimal below 10 mm).
inline std::string formatDims(float width, float height) {
    auto one = [](float v) {
        char buffer[16];
        float rounded = std::round(v * 10.0f) / 10.0f;
        if (rounded >= 10.0f || rounded == std::floor(rounded)) {
            snprintf(buffer, sizeof(buffer), "%.0f", rounded);
        } else {
            snprintf(buffer, sizeof(buffer), "%.1f", rounded);
        }
        return std::string(buffer);
    };
    return one(width) + "x" + one(height);
}

// True for G-code files the program screen can run.
inline bool isGCodeFile(const std::string& name) {
    size_t dot = name.find_last_of('.');
    if (dot == std::string::npos) return false;
    std::string ext = name.substr(dot + 1);
    for (char& ch : ext) {
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    }
    return ext == "gcode" || ext == "gc" || ext == "nc" || ext == "txt";
}

} // namespace ui

#endif // UI_FORMAT_H
