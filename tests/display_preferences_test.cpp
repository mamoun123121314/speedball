#include "app/display_preferences.hpp"

#include <fstream>
#include <gtest/gtest.h>
#include <random>

namespace speedball {
namespace {
class DisplayPreferencesTest : public ::testing::Test {
protected:
    const std::filesystem::path dir = std::filesystem::temp_directory_path() /
        ("speedball-display-" + std::to_string(std::random_device{}()));
    const std::filesystem::path file = dir / "display.prefs";
    void SetUp() override { ASSERT_TRUE(std::filesystem::create_directory(dir)); }
    void TearDown() override { std::filesystem::remove_all(dir); }
};

TEST_F(DisplayPreferencesTest, RoundTripsAndReplacesFullscreenWidth)
{
    for (int width : {83, 100, 70}) {
        ASSERT_TRUE(save_fullscreen_width(file, width));
        EXPECT_EQ(load_fullscreen_width(file), width);
    }
}

TEST_F(DisplayPreferencesTest, MissingOrInvalidFileDefaultsToFullWidth)
{
    EXPECT_EQ(load_fullscreen_width(file), 100);
    for (const char* text : {"", "garbage", "69", "101", "999999999999999999999", "85.5", "85%", "85\n90"}) {
        SCOPED_TRACE(text);
        ASSERT_TRUE(std::ofstream(file) << text);
        EXPECT_EQ(load_fullscreen_width(file), 100);
    }
}

TEST_F(DisplayPreferencesTest, InvalidSavePreservesPreviousWidth)
{
    ASSERT_TRUE(save_fullscreen_width(file, 91));
    for (int width : {69, 101}) {
        EXPECT_FALSE(save_fullscreen_width(file, width));
        EXPECT_EQ(load_fullscreen_width(file), 91);
    }
}

TEST_F(DisplayPreferencesTest, DirectoryInPlaceOfFileIsNotReplaced)
{
    ASSERT_TRUE(std::filesystem::create_directory(file));
    EXPECT_EQ(load_fullscreen_width(file), 100);
    EXPECT_FALSE(save_fullscreen_width(file, 80));
    EXPECT_TRUE(std::filesystem::is_directory(file));
    EXPECT_FALSE(save_fullscreen_width(dir / "missing" / "display.prefs", 80));
}
}
}
