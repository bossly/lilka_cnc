#include <unity.h>

#include "ui/Format.h"

void setUp() {}
void tearDown() {}

void test_formatCoord_rounds_to_two_decimals() {
    TEST_ASSERT_EQUAL_STRING("12.50", ui::formatCoord(12.4999f).c_str());
}

void test_formatCoord_keeps_negative_sign() {
    TEST_ASSERT_EQUAL_STRING("-4.00", ui::formatCoord(-4.0f).c_str());
}

void test_formatCoord_drops_negative_zero() {
    TEST_ASSERT_EQUAL_STRING("0.00", ui::formatCoord(-0.001f).c_str());
}

void test_formatDuration_zero() {
    TEST_ASSERT_EQUAL_STRING("00:00", ui::formatDuration(0).c_str());
}

void test_formatDuration_under_a_minute() {
    TEST_ASSERT_EQUAL_STRING("00:59", ui::formatDuration(59).c_str());
}

void test_formatDuration_over_an_hour() {
    TEST_ASSERT_EQUAL_STRING("1:01:05", ui::formatDuration(3665).c_str());
}

void test_nextStep_coarse_goes_fine() {
    TEST_ASSERT_EQUAL_FLOAT(ui::STEP_FINE, ui::nextStep(ui::STEP_COARSE));
}

void test_nextStep_fine_goes_coarse() {
    TEST_ASSERT_EQUAL_FLOAT(ui::STEP_COARSE, ui::nextStep(ui::STEP_FINE));
}

void test_percentDone_handles_zero_total() {
    TEST_ASSERT_EQUAL_INT(0, ui::percentDone(5, 0));
}

void test_percentDone_rounds_down() {
    TEST_ASSERT_EQUAL_INT(65, ui::percentDone(1204, 1842));
}

void test_percentDone_clamps_to_100() {
    TEST_ASSERT_EQUAL_INT(100, ui::percentDone(20, 10));
}

void test_formatSize_kilobytes() {
    TEST_ASSERT_EQUAL_STRING("48 KB", ui::formatSize(48 * 1024).c_str());
}

void test_formatSize_bytes() {
    TEST_ASSERT_EQUAL_STRING("512 B", ui::formatSize(512).c_str());
}

void test_isGCodeFile_accepts_known_extensions_any_case() {
    TEST_ASSERT_TRUE(ui::isGCodeFile("logo.NC"));
}

void test_isGCodeFile_rejects_other_files() {
    TEST_ASSERT_FALSE(ui::isGCodeFile("photo.png"));
}

void test_formatDims_whole_millimetres() {
    TEST_ASSERT_EQUAL_STRING("40x30", ui::formatDims(40.04f, 29.96f).c_str());
}

void test_formatDims_small_sizes_keep_one_decimal() {
    TEST_ASSERT_EQUAL_STRING("2.5x1", ui::formatDims(2.5f, 1.0f).c_str());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_formatCoord_rounds_to_two_decimals);
    RUN_TEST(test_formatCoord_keeps_negative_sign);
    RUN_TEST(test_formatCoord_drops_negative_zero);
    RUN_TEST(test_formatDuration_zero);
    RUN_TEST(test_formatDuration_under_a_minute);
    RUN_TEST(test_formatDuration_over_an_hour);
    RUN_TEST(test_nextStep_coarse_goes_fine);
    RUN_TEST(test_nextStep_fine_goes_coarse);
    RUN_TEST(test_percentDone_handles_zero_total);
    RUN_TEST(test_percentDone_rounds_down);
    RUN_TEST(test_percentDone_clamps_to_100);
    RUN_TEST(test_formatSize_kilobytes);
    RUN_TEST(test_formatSize_bytes);
    RUN_TEST(test_isGCodeFile_accepts_known_extensions_any_case);
    RUN_TEST(test_isGCodeFile_rejects_other_files);
    RUN_TEST(test_formatDims_whole_millimetres);
    RUN_TEST(test_formatDims_small_sizes_keep_one_decimal);
    return UNITY_END();
}
