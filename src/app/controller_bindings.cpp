#include "app/controller_bindings.hpp"

#include <chrono>
#include <fstream>
#include <nlohmann/json.hpp>

namespace speedball {
namespace {
struct ButtonName { std::string_view key, label; };
constexpr std::array<ButtonName, static_cast<int>(PadButton::Count)> names{{
    {"south", "BOTTOM FACE"}, {"east", "RIGHT FACE"}, {"west", "LEFT FACE"}, {"north", "TOP FACE"},
    {"left-shoulder", "LEFT BUMPER"}, {"right-shoulder", "RIGHT BUMPER"},
    {"left-stick", "LEFT STICK CLICK"}, {"right-stick", "RIGHT STICK CLICK"},
    {"", "SELECT"}, {"", "GUIDE"}, {"", "START"}, {"", "DPAD LEFT"}, {"", "DPAD RIGHT"},
    {"", "DPAD UP"}, {"", "DPAD DOWN"}, {"", "EXTRA BUTTON"}, {"", "PADDLE 1"}, {"", "PADDLE 2"},
    {"", "PADDLE 3"}, {"", "PADDLE 4"}, {"", "TOUCHPAD"}
}};

ButtonName name_for(PadButton button)
{
    const auto index = static_cast<std::size_t>(button);
    return index < names.size() ? names[index] : ButtonName{"", "UNKNOWN"};
}

std::optional<PadButton> parse_button(const nlohmann::json& slot, const char* field)
{
    const auto it = slot.find(field);
    if (it == slot.end() || !it->is_string()) return {};
    const auto& key = it->get_ref<const std::string&>();
    if (key.empty()) return {};
    for (std::size_t i = 0; i < names.size(); ++i)
        if (names[i].key == key) return static_cast<PadButton>(i);
    return {};
}
}

std::string_view pad_button_label(PadButton button)
{
    return name_for(button).label;
}

bool bind_button(ControllerBinding& binding, ControllerAction action, PadButton button)
{
    if (name_for(button).key.empty()) return false;
    if (action == ControllerAction::Jump) {
        if (button == binding.power) return false;
        binding.jump = button;
    } else {
        if (button == binding.jump) return false;
        binding.power = button;
    }
    return true;
}

ControllerBindings load_controller_bindings(const std::filesystem::path& path)
{
    ControllerBindings bindings{};
    std::ifstream input(path);
    if (!input) return bindings;
    const auto data = nlohmann::json::parse(input, nullptr, false);
    if (!data.is_object() || !data.contains("version") || data["version"] != 1 ||
        !data.contains("slots") || !data["slots"].is_array()) return bindings;
    const auto& slots = data["slots"];
    for (std::size_t i = 0; i < bindings.size() && i < slots.size(); ++i) {
        const auto jump = parse_button(slots[i], "jump");
        const auto power = parse_button(slots[i], "power");
        if (jump && power && jump != power) bindings[i] = {*jump, *power};
    }
    return bindings;
}

bool save_controller_bindings(const std::filesystem::path& path, const ControllerBindings& bindings)
{
    if (path.empty()) return false;
    auto slots = nlohmann::json::array();
    for (const auto& binding : bindings)
        slots.push_back({{"jump", name_for(binding.jump).key}, {"power", name_for(binding.power).key}});
    const nlohmann::json data{{"version", 1}, {"slots", slots}};
    auto temporary = path;
    temporary += ".tmp-" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    std::ofstream output(temporary);
    if (!output) return false;
    output << data.dump(2) << '\n';
    output.close();
    std::error_code error;
    if (output) {
        std::filesystem::rename(temporary, path, error);
        if (!error) return true;
    }
    std::filesystem::remove(temporary, error);
    return false;
}

}
