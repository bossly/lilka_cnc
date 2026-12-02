#include <unity.h>

#include "gcode/Toolpath.h"

namespace {

struct Recorder {
    gcode::Bounds all;
    gcode::Bounds cuts;
    int segments = 0;
    int rapids = 0;

    void feed(gcode::PathParser& parser, const char* line) {
        parser.feed(line, [this](gcode::Point a, gcode::Point b, bool rapid) {
            segments++;
            all.add(a);
            all.add(b);
            if (rapid) {
                rapids++;
            } else {
                cuts.add(a);
                cuts.add(b);
            }
        });
    }
};

} // namespace

void setUp() {}
void tearDown() {}

void test_absolute_moves_reach_target() {
    gcode::PathParser parser;
    Recorder r;
    r.feed(parser, "G90 G1 X10 Y5 F800");
    TEST_ASSERT_EQUAL_FLOAT(10, parser.position().x);
}

void test_relative_moves_accumulate() {
    gcode::PathParser parser;
    Recorder r;
    r.feed(parser, "G91");
    r.feed(parser, "G1 X10");
    r.feed(parser, "G1 X5");
    TEST_ASSERT_EQUAL_FLOAT(15, parser.position().x);
}

void test_motion_mode_is_modal() {
    gcode::PathParser parser;
    Recorder r;
    r.feed(parser, "G0 X1");
    r.feed(parser, "X2 Y2");
    TEST_ASSERT_EQUAL_INT(2, r.rapids);
}

void test_rapids_are_kept_out_of_cut_bounds() {
    gcode::PathParser parser;
    Recorder r;
    r.feed(parser, "G0 X50 Y50");
    r.feed(parser, "G1 X60 Y50");
    TEST_ASSERT_EQUAL_FLOAT(50, r.cuts.minX);
}

void test_comments_are_ignored() {
    gcode::PathParser parser;
    Recorder r;
    r.feed(parser, "G1 (X99) X3 ; Y99");
    TEST_ASSERT_EQUAL_FLOAT(0, parser.position().y);
}

void test_lines_without_xy_do_not_move() {
    gcode::PathParser parser;
    Recorder r;
    r.feed(parser, "M3 S1000");
    TEST_ASSERT_EQUAL_INT(0, r.segments);
}

void test_inches_are_converted_to_mm() {
    gcode::PathParser parser;
    Recorder r;
    r.feed(parser, "G20 G1 X1");
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 25.4f, parser.position().x);
}

void test_home_command_is_not_a_move() {
    gcode::PathParser parser;
    Recorder r;
    r.feed(parser, "G28 X0 Y0");
    TEST_ASSERT_EQUAL_INT(0, r.segments);
}

void test_ccw_semicircle_bulges_up() {
    // From (10,0) to (-10,0) around the origin, counter-clockwise: passes through (0,10).
    gcode::PathParser parser;
    Recorder r;
    r.feed(parser, "G0 X10 Y0");
    r.feed(parser, "G3 X-10 Y0 I-10 J0");
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 10.0f, r.cuts.maxY);
}

void test_cw_semicircle_bulges_down() {
    gcode::PathParser parser;
    Recorder r;
    r.feed(parser, "G0 X10 Y0");
    r.feed(parser, "G2 X-10 Y0 I-10 J0");
    TEST_ASSERT_FLOAT_WITHIN(0.1f, -10.0f, r.cuts.minY);
}

void test_full_circle_when_end_equals_start() {
    gcode::PathParser parser;
    Recorder r;
    r.feed(parser, "G0 X5 Y0");
    r.feed(parser, "G2 X5 Y0 I-5 J0");
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 10.0f, r.cuts.width());
}

void test_arc_ends_exactly_on_target() {
    gcode::PathParser parser;
    Recorder r;
    r.feed(parser, "G0 X10 Y0");
    r.feed(parser, "G3 X0 Y10 I-10 J0");
    TEST_ASSERT_EQUAL_FLOAT(10, parser.position().y);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_absolute_moves_reach_target);
    RUN_TEST(test_relative_moves_accumulate);
    RUN_TEST(test_motion_mode_is_modal);
    RUN_TEST(test_rapids_are_kept_out_of_cut_bounds);
    RUN_TEST(test_comments_are_ignored);
    RUN_TEST(test_lines_without_xy_do_not_move);
    RUN_TEST(test_inches_are_converted_to_mm);
    RUN_TEST(test_home_command_is_not_a_move);
    RUN_TEST(test_ccw_semicircle_bulges_up);
    RUN_TEST(test_cw_semicircle_bulges_down);
    RUN_TEST(test_full_circle_when_end_equals_start);
    RUN_TEST(test_arc_ends_exactly_on_target);
    return UNITY_END();
}
