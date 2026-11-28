# Map Selection Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Let each local player vote after character selection and play the winning one of six arenas.

**Architecture:** Immutable layout data describes playable geometry in one coordinate space for simulation and drawing. Lobby owns the vote until resolution; the resulting lineup carries the map into the match and rematches.

**Tech Stack:** C++23, focused Hazel/SDL2 runtime, CMake, GTest. No new dependencies.

**Spec:** `docs/superpowers/specs/2026-11-28-map-selection-design.md`

## Global Constraints

- Local 1v1/2v2 only; Default preserves existing gameplay and geometry.
- Show the entire arena in 4:3 and 16:9; no external map format or editor.
- Preserve first-to-three, individual Heating Up credit, goal-line saves, and the character-selection soundtrack during voting.
- No commit or push without a request.

## Review Focus

- A corner or divider hit must not count as crossing its neighboring goal.
- A warp must not immediately retrigger or send a body to a different lane.
- A center gap must not send the untouched kickoff ball into a loop.
- Losing a controller must not finalize a short-handed vote.
- Multiple players voting for one map must remain distinguishable in 4:3.

---

### 1. Define and validate six immutable layouts

Files: `src/match/arena.hpp`, new `src/match/arena.cpp`, `src/match/match.hpp`, `CMakeLists.txt`, `tests/match_flow_test.cpp`.

- [ ] Add a parameterized layout test; build and observe the missing layout interface. Assert Default's existing three platform bounds; Open has zero platforms and the same two goal mouths as Default. Assert Vertical has four mouths, two defended by each team; Five Platforms has two independent same-column vertical warp pairs.
- [ ] Introduce `arena::MapId { Default, Open, ThreePlatforms, FourPlatforms, FivePlatforms, Vertical }` and `const arena::Layout& arena::layout(arena::MapId)`. Store display name, solids, grass surfaces, oriented goal planes with defending side, paired warp segments, smog, stationary kickoff and mirrored seat spawns. Keep segment orientation independent of team. Move shared geometry types to the arena boundary rather than including match state in layout data.
- [ ] Trace playable outlines and openings from the five named reference images into the existing 320×180 world, not from HUD meters or particle effects. Use identical shapes for collidable and drawn dividers and rounded approaches. Verify each layout lookup, segment pairing and all spawns are in bounds.

### 2. Simulate play, scoring and reset on the selected map

Files: `src/match/match.{hpp,cpp}`, `tests/{match_flow,rally,power_shot}_test.cpp`.

- [ ] Write failing step-based cases for both directions of every warp (ball and player), both ends of every goal segment, solid divider hits, safe spawns for four seats, stationary kickoff after settling and retention after reset. For Vertical launch from the field toward each of the four mouths; assert the defending team's health alone decreases. For Five Platforms shoot from opposite directions beneath the center platform. Test a real last-moment save and two credited goals with teams mirrored.
- [ ] Implement `Match make_match(Mode, arena::MapId map = arena::MapId::Default)` and retain `Match::map` on kickoff/reset. Replace fixed bounds in movement, ball substeps, smog checks, wrap and scoring with layout queries. Translate warp offset and preserve velocity, emitting one Wrap per crossing. Resolve swept contacts up to the earliest goal crossing before awarding its defending side; players cannot score by crossing a goal themselves.
- [ ] Run match, rally and power tests, including unchanged Default expectations. Check resting kickoffs, high-speed seam hits and goal-line saves before moving on.

### 3. Add seat-owned voting and resolve ties

Files: `src/app/lobby.{hpp,cpp}`, `tests/lobby_test.cpp`.

- [ ] Write failing tests for ready character lineup entering voting (not gameplay), every cursor initially Default, cycling and independent lock/unlock, inputs from unjoined seats, and disconnect while locked. Assert a 2–1–1 ballot has a single leader; 1–1, 2–2 and four-way splits return exactly their tied leaders.
- [ ] Extend `LobbyState` with voting/result phases, independent cursor and lock per occupied seat, and selected winner. Add `std::vector<arena::MapId> vote_leaders(const LobbyState&)`. Draw a uniform index over leaders once when the last seat confirms; retain result rather than redrawing during rendering. Return to roster repair on loss of a required seat, discarding the incomplete vote. Carry winner as `Lineup::map`.
- [ ] Exercise every possible tie index with a controlled draw; verify no duplicate confirm rerolls. Run lobby tests.

### 4. Draw arenas and integrate the vote, reveal and audio

Files: `src/view/{arena_view,setup_view}.{hpp,cpp}`, `src/platform/window.cpp`, `src/app/game_layer.{hpp,cpp}`, `tests/{setup_view,setup_flow,virtual_controller,audio}_test.cpp`.

- [ ] Add failing view/flow cases: six named cards, numbered markers for four votes on one card, both viewport shapes, mixed keyboard/controller votes, uninterrupted setup music, selected arena on kickoff and rematch, fresh Default cursors after returning to setup.
- [ ] Replace Default-only static arena drawing with layout-driven field drawing reusable inside a preview rectangle. Keep HUD and live effects out of previews. Add a 3×2 map grid to the setup frame; show each seat's number, color and lock status. Render the winning name for 1 second under lobby music, then call `make_match(lineup_->mode, lineup_->map)`. Do not switch audio scene at character-to-map transition. Ensure rematch bypasses voting but a fresh lobby does not.
- [ ] Run `uvx cmake --build --preset dev` then `uvx --from cmake ctest --preset dev --output-on-failure` (expected: no failures). During each earlier red/green cycle use the same build and CTest with `-R` matching the changed suites. Playtest all six against the references, with special attention to the Vertical mouths, center goals, extra warps, vote legibility and music continuity. Report any unverified hardware/visual checks separately.
