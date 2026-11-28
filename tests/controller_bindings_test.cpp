#include "app/controller_bindings.hpp"
#include "app/controller_settings.hpp"

#include <fstream>
#include <gtest/gtest.h>
#include <random>

namespace speedball {
namespace {
class ControllerBindingsTest : public ::testing::Test {
protected:
    const std::filesystem::path dir = std::filesystem::temp_directory_path() /
        ("speedball-bindings-" + std::to_string(std::random_device{}()));
    const std::filesystem::path file = dir / "bindings.json";
    void SetUp() override { ASSERT_TRUE(std::filesystem::create_directory(dir)); }
    void TearDown() override { std::filesystem::remove_all(dir); }
};

TEST_F(ControllerBindingsTest, SavesAndReplacesBindingsByPlayerSlot)
{
    ControllerBindings bindings{};
    ASSERT_TRUE(save_controller_bindings(file, bindings));
    ASSERT_TRUE(bind_button(bindings[1], ControllerAction::Jump, PadButton::RightShoulder));
    ASSERT_TRUE(save_controller_bindings(file, bindings));
    const auto restored = load_controller_bindings(file);
    EXPECT_EQ(restored[1].jump, PadButton::RightShoulder);
    EXPECT_EQ(restored[0].jump, PadButton::South);
    EXPECT_EQ(restored[3].power, PadButton::West);
}

TEST_F(ControllerBindingsTest, InvalidSlotDoesNotEraseValidNeighbors)
{
    std::ofstream(file) << R"({"version":1,"slots":[{"jump":"south","power":"south"},{"jump":"north","power":"right-stick"},{"jump":"start","power":"west"}]})";
    const auto bindings = load_controller_bindings(file);
    EXPECT_EQ(bindings[0].power, PadButton::West);
    EXPECT_EQ(bindings[1].jump, PadButton::North);
    EXPECT_EQ(bindings[1].power, PadButton::RightStick);
    EXPECT_EQ(bindings[2].jump, PadButton::South);
    std::ofstream(file) << "{bad json";
    EXPECT_EQ(load_controller_bindings(file)[1].jump, PadButton::South);
}

TEST_F(ControllerBindingsTest, ReservedAndConflictingButtonsDoNotReplaceBindings)
{
    ControllerBinding binding;
    EXPECT_FALSE(bind_button(binding, ControllerAction::Jump, PadButton::Start));
    EXPECT_FALSE(bind_button(binding, ControllerAction::Jump, PadButton::West));
    EXPECT_EQ(binding.jump, PadButton::South);
}

TEST_F(ControllerBindingsTest, RemappedPowerForwardsBothEdgesAndDropsAnUnpairedRelease)
{
    using enum PadButton;
    ControllerBindings bindings{};
    ASSERT_TRUE(bind_button(bindings[1], ControllerAction::Power, RightStick));
    ASSERT_TRUE(save_controller_bindings(file, bindings));
    ControllerSettings settings(file);
    LocalInputEvent press{{InputKind::Controller, 2}, LocalButton::Unmapped, true, RightStick};
    auto release = press;
    release.pressed = false;
    EXPECT_FALSE(settings.gameplay_edge(1, press, true));
    EXPECT_FALSE(settings.gameplay_edge(2, release, false));
    const auto down = settings.gameplay_edge(2, press, true);
    ASSERT_TRUE(down);
    EXPECT_EQ(down->action, ControllerAction::Power);
    EXPECT_TRUE(down->pressed);
    const auto up = settings.gameplay_edge(2, release, false);
    ASSERT_TRUE(up);
    EXPECT_EQ(up->action, ControllerAction::Power);
    EXPECT_FALSE(up->pressed);
    ASSERT_TRUE(settings.gameplay_edge(2, press, true));
    settings.clear_gameplay_edges();
    EXPECT_FALSE(settings.gameplay_edge(2, release, false));
}

TEST_F(ControllerBindingsTest, SaveFailureLeavesExistingDestinationIntact)
{
    ASSERT_TRUE(std::filesystem::create_directory(file));
    EXPECT_FALSE(save_controller_bindings(file, {}));
    EXPECT_TRUE(std::filesystem::is_directory(file));
}
}
}
