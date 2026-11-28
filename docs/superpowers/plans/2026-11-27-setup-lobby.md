# Speedball Setup Lobby Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Launch into a Speedball title screen, then let two or four local players choose a team and character in one shared lobby and start a real match.

**Architecture:** A headless lobby owns seat state and produces a validated lineup; the SDL input adapter translates physical devices to actions with stable source IDs. `GameLayer` changes screens and hands the lineup to the existing match, while the view draws either the setup screen or the arena in the fitted logical viewport.

**Tech Stack:** C++23, Hazel game layer, SDL2, CMake, Conan, GTest. No new dependencies.

**Spec:** `docs/superpowers/specs/2026-11-27-setup-lobby-design.md`. This expands Task 5 of `docs/superpowers/plans/2026-11-27-speedball.md`; the earlier plan still applies to in-match controller recovery.

## Global Constraints

- Local shared screen only: `1v1` or `2v2`. Players explicitly choose `PURPLE` or `GREEN`; no auto-assignment.
- Two existing keyboard layouts, plus mapped controllers; give each joined source a visible `P1`–`P4` ID. Keep duplicate character picks.
- Four fixed portrait-and-description cards; labels encode player ID and team, not color alone. Fit both `16:9` and `4:3` without changing match geometry.
- `START MATCH` requires two full teams and all seats locked, then a separate action. Rematch retains the lineup. No match physics, scoring, or character ability changes.
- Work inline on `main` as previously authorized; no staging, committing, or branching without a separate request.

## Review Focus

- The key press that enters the lobby or locks the last character must not also start a match (Tasks 1 and 3).
- Four duplicate picks must leave four readable, non-overlapping identifiers on one card (Task 2).
- Leaving an early seat must not renumber already joined players or move their picks (Task 1).
- Controller enumeration changes must not move an active player or let a replacement inherit another seat (Task 3).
- Losing a controller mid-dissolve must preserve the score, freeze the timer and discard stale move/jump/dive input (Task 4).

---

### Task 1: Define the title-to-lineup state transitions

**Create:** `src/app/lobby.hpp`, `src/app/lobby.cpp`, `tests/lobby_test.cpp`. **Modify:** `CMakeLists.txt`.

**Interface:** `InputId` is a tagged keyboard-layout or controller-instance ID; `MenuAction` is `Left`, `Right`, `Up`, `Down`, `Confirm`, `Back`, `Start`, or `Disconnected`. `LobbyState` begins in `Title`, stores the selected `Mode` and four indexed `LobbySeat` slots. Joined slots retain their index until leaving. `std::optional<Lineup> handle_menu(LobbyState&, InputId, MenuAction)` returns a lineup only on an accepted, explicit start. `bool ready(const LobbyState&)` is the view's start-prompt predicate. A `Lineup` contains `Mode` and `std::array<LineupSeat,4>`; each active entry carries `InputId`, original player number, `Side`, and `Character`. Active entries are packed Purple then Green, preserving player-number order within each team so they align with `make_match` slots.

- [ ] Add `Lobby.*` tests. Confirming `1v1` from the title opens an empty lobby; confirming from an unjoined input joins without setting a team. Assert `EXPECT_FALSE(ready(lobby))` with any seat missing or unlocked. A full-team attempt leaves that seat unassigned and produces `TEAM FULL` for that seat. Two keyboard IDs plus two pads, one plus three and four pads each produce a valid 2v2 lineup; a repeated input cannot take a second slot. Start from an unjoined input or the final lock press yields `std::nullopt`; an explicit joined `Start` yields an ordered lineup. Test duplicate characters, back from locked to browse to team choice, disconnect while controlling `P1`, unchanged `P2` selection and original player number, and back from an empty lobby to `Title`.
- [ ] Run `cmake --build --preset dev` then `ctest --preset dev -R '^Lobby\\.' --output-on-failure`; expect missing lobby behavior or interface, not a zero-test pass.
- [ ] Implement the state transitions. Join on Confirm, team selection uses left/right and Confirm, grid selection uses directional actions and Confirm, Back unwinds only that player's current step. Disconnection releases only that slot. Use the existing `Character` enum and preserve duplicate picks.
- [ ] Rebuild and rerun `Lobby.*`; expect all tests to pass.

### Task 2: Draw the intro and the shared 2×2 grid

**Create:** `src/view/setup_view.hpp`, `src/view/setup_view.cpp`, `src/view/pixel_text.hpp`, `src/view/pixel_text.cpp`, `tests/setup_view_test.cpp`. **Modify:** `src/view/arena_view.cpp`, `src/view/arena_view.hpp`, `CMakeLists.txt`.

**Interface:** `SetupFrame make_setup_frame(const LobbyState&)` contains the title/mode or four cards, copy, browsing markers, locked badges by card, and lobby prompts. `void ArenaView::draw_setup(const SetupFrame&)` draws into the same SDL scene target and reuses the character sheet textures. Extract the existing glyph drawing into a shared pixel-text module; do not add a font dependency.

- [ ] Write `SetupView.*` tests: the card order is Layne, Scott, Kurt, Chris; texts match the approved spec; four locked picks on one card produce four distinct `P# · TEAM` labels whose layout rectangles are inside that card and disjoint from the portrait and description. Verify browsing markers are not locked badges, `START MATCH` is absent before readiness, and all card bounds fit the logical viewport.
- [ ] Rebuild and run `ctest --preset dev -R '^SetupView' --output-on-failure`; expect a red result for the missing setup view.
- [ ] Implement title/menu layout and quadrant cards. Reserve a 2×2 badge strip on each card for the worst case rather than shrinking portrait and description when more players lock. Display current controls/status near the lower edge. Reuse `fit_viewport`; style the screen in the game's black/white palette with purple and green markers.
- [ ] Rebuild and rerun `SetupView.*` and `Viewport.*`; expect all tests to pass.

### Task 3: Route keyboard and gamepad input and launch the selected lineup

**Create:** `src/platform/input.hpp`, `src/platform/input.cpp`, `tests/setup_flow_test.cpp`. **Modify:** `src/platform/window.cpp`, `src/app/game_layer.{hpp,cpp}`, `src/app/benchmark.cpp`, `CMakeLists.txt`, `README.md`.

**Interface:** platform delivers tagged `LocalInputEvent` records carrying `InputId`, a menu or gameplay action, and press/release where appropriate, never SDL controller handles. `GameLayer` owns `LobbyState`, consumes `handle_menu`, and creates match state with `make_match(lineup.mode)`. `std::optional<SetupFrame> GameLayer::setup_frame() const` selects the setup presenter when not in a match. Keep the benchmark on its independent scripted path.

- [ ] Add `SetupFlow.*` tests using synthetic local input events at the game layer: one confirm cannot advance across two screen transitions; held/repeated confirmation cannot skip an explicit start; a shuffled arrival order maps to the proper team and locks the correct roster. Start real 1v1 and 2v2 with arranged lineups and assert their presentation uses the chosen sprites, team flags, seat numbers and character-based results. Verify the game-over actions retain the roster for rematch or return to the setup lobby.
- [ ] Rebuild and run `ctest --preset dev -R '^SetupFlow' --output-on-failure`; expect failure before routing is in place.
- [ ] Translate input through SDL2 controller instance IDs, with RAII handles in the adapter. Use `WASD` plus `Space`/`Q` for Purple-layout menus, arrows plus `Enter`/`Backspace` for the other layout; use D-pad, south/east buttons, and Start for controllers. Provide each keyboard layout's explicit Start binding (`E` or right Shift) and list menu controls in the UI/README. Preserve the move/jump/dive gameplay bindings regardless of team. Use controller horizontal movement, south-button jump and downward double-tap for dive. Ignore repeat on edge-triggered actions.
- [ ] Wire the intro/lobby to normal startup and the lineup to match input, sprites, quotes and winner names. Clear held state when entering or leaving gameplay. Show the stable `P#` beside each player in their team's color. Keep a separate match return action on game over.
- [ ] Rebuild and run `SetupFlow.*` and the full suite. Manually open 16:9 and 4:3, check all cards with four duplicate badges, and play one keyboard 1v1 through kickoff. Check mixed controller setup on real hardware when available; record any unavailable devices as unverified.

### Task 4: Keep the match intact on controller removal

**Modify:** `src/platform/input.cpp`, `src/app/game_layer.{hpp,cpp}`, `src/view/arena_view.{hpp,cpp}`, `tests/setup_flow_test.cpp`, `README.md`.

**Interface:** `Disconnected` removes an idle lobby seat but marks an active lineup seat vacant without changing lineup teams or characters. Joining the vacant seat uses a distinct, currently unassigned input and requires an explicit resume once no vacancies remain.

- [ ] Add `SetupFlow.DisconnectDuringDissolve`: after a score, disconnect one assigned controller, expect its original `P#` on screen, no clock advance or score change, no reassignment from another occupied input, and no move/jump/dive from the previous occupant after rejoin. Assert a newly enumerated controller cannot take a slot until it explicitly joins, and multiple vacancies are resolved in ascending `P#` order.
- [ ] Rebuild and run `ctest --preset dev -R 'DisconnectDuringDissolve' --output-on-failure`; expect failure before recovery is implemented.
- [ ] Implement vacancy tracking and pause through `MatchClock`; clear all held and buffered actions on disconnect and focus loss. Forward only matched fresh events from the replacement input. Do not conflate device removal with `Back` on the gameplay screen.
- [ ] Rebuild, run the full suite and document the reconnect prompt. Verify unplug/rejoin in real mixed-input 2v2 if hardware is available, including pause in the middle of a dissolve. Record unavailable hardware separately from headless verification.
