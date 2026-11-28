#include "app/lobby.hpp"

#include <algorithm>

namespace speedball {

bool ready(const LobbyState& lobby)
{
    const int capacity = lobby.mode == Mode::OneVsOne ? 1 : 2;
    std::array<int, 2> locked{};
    for (const auto& seat : lobby.seats)
        if (seat.input && seat.team && seat.locked) ++locked[*seat.team == Side::Right];
    return !lobby.title && locked[0] == capacity && locked[1] == capacity;
}

std::optional<Lineup> handle_menu(LobbyState& lobby, InputId input, MenuAction action)
{
    if (input.kind == InputKind::Keyboard && (input.instance < 0 || input.instance > 1)) return {};
    if (lobby.title) {
        if (action == MenuAction::Left || action == MenuAction::Right ||
            action == MenuAction::Up || action == MenuAction::Down)
            lobby.mode = lobby.mode == Mode::OneVsOne ? Mode::TwoVsTwo : Mode::OneVsOne;
        if (action == MenuAction::Confirm || action == MenuAction::Start) lobby.title = false;
        return {};
    }
    auto seat = std::ranges::find(lobby.seats, std::optional{input}, &LobbySeat::input);
    if (seat == lobby.seats.end()) {
        const int joined = std::ranges::count_if(lobby.seats, [](const LobbySeat& s) { return s.input.has_value(); });
        if (action == MenuAction::Back && joined == 0) lobby.title = true;
        if (action == MenuAction::Confirm && joined < (lobby.mode == Mode::OneVsOne ? 2 : 4))
            std::ranges::find(lobby.seats, std::optional<InputId>{}, &LobbySeat::input)->input = input;
        return {};
    }
    if (action == MenuAction::Disconnected) *seat = {};
    else if (action == MenuAction::Back) {
        seat->status = {};
        if (seat->locked) seat->locked = false;
        else if (seat->team) seat->team.reset();
        else *seat = {};
    } else if (action == MenuAction::Start && ready(lobby)) {
        Lineup lineup{lobby.mode};
        int i = 0;
        for (Side team : {Side::Left, Side::Right})
            for (std::size_t j = 0; j < lobby.seats.size(); ++j) {
                const auto& selected = lobby.seats[j];
                if (selected.input && selected.team == team && selected.locked)
                    lineup.seats[i++] = {*selected.input, static_cast<int>(j + 1), team, selected.character};
            }
        return lineup;
    } else if (!seat->team) {
        if (action == MenuAction::Left || action == MenuAction::Right) {
            seat->cursor_team = action == MenuAction::Left ? Side::Left : Side::Right;
            seat->status = {};
        }
        if (action == MenuAction::Confirm) {
            const int capacity = lobby.mode == Mode::OneVsOne ? 1 : 2;
            if (std::ranges::count(lobby.seats, std::optional{seat->cursor_team}, &LobbySeat::team) < capacity)
                seat->team = seat->cursor_team;
            else seat->status = "TEAM FULL";
        }
    } else if (!seat->locked) {
        int index = static_cast<int>(seat->character);
        if (action == MenuAction::Left) index &= 2;
        if (action == MenuAction::Right) index |= 1;
        if (action == MenuAction::Up) index &= 1;
        if (action == MenuAction::Down) index |= 2;
        seat->character = static_cast<Character>(index);
        if (action == MenuAction::Confirm) seat->locked = true;
    }
    return {};
}

}
