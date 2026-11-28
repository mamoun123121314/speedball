#include "view/setup_view.hpp"

namespace speedball {

SetupFrame make_setup_frame(const LobbyState& lobby)
{
    constexpr std::array<std::string_view, 4> descriptions{
        "Leather jacket. Cool under pressure.", "Spiked hair. All attitude.",
        "Oval glasses. Quiet intensity.", "Tank top. A commanding presence."};
    SetupFrame frame{};
    frame.title = lobby.title;
    frame.mode = lobby.mode;
    frame.ready = ready(lobby);
    for (int i = 0; i < 4; ++i) {
        const int x = 8 + i % 2 * 154, y = 22 + i / 2 * 62;
        frame.cards[i] = {{x,y,150,59}, {x+4,y+3,32,32}, {x+39,y+17,108,17}, character_names[i], descriptions[i]};
        const auto& seat = lobby.seats[i];
        const std::string number = "P" + std::to_string(i+1);
        if (!seat.input) {
            if (i < (lobby.mode == Mode::OneVsOne ? 2 : 4)) frame.seat_status[i] = number + " PRESS CONFIRM TO JOIN";
            continue;
        }
        const Side team = seat.team.value_or(seat.cursor_team);
        const char* team_name = team == Side::Left ? "PURPLE" : "GREEN";
        if (!seat.status.empty()) frame.seat_status[i] = number + " " + std::string(seat.status);
        else if (!seat.team) frame.seat_status[i] = number + " CHOOSE: " + team_name;
        else frame.seat_status[i] = number + (seat.locked ? " LOCKED" : " PICK A CHARACTER");
    }
    for (int i = 0; i < 4; ++i) {
        const auto& seat = lobby.seats[i];
        if (!seat.input || !seat.team) continue;
        auto& card = frame.cards[static_cast<int>(seat.character)];
        const int index = card.badge_count++;
        card.badges[index] = {
            {card.bounds.x + 4 + index % 2 * 72, card.bounds.y + 37 + index / 2 * 10, 70, 9},
            "P" + std::to_string(i+1) + " · " + (*seat.team == Side::Left ? "PURPLE" : "GREEN"),
            *seat.team, seat.locked};
    }
    return frame;
}

}
