# Heating Up Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Award the scorer of two consecutive goals one Power Shot charge, then let them ignite, catch, aim, and fire within the two countdowns.

**Architecture:** The match module owns last-touch credit, the per-seat charge, and the fixed-tick power-shot sequence. The input adapter forwards press and release edges; the game layer and view present read-only snapshots of the same aiming direction the solver will fire.

**Tech Stack:** Existing C++23, Hazel, SDL2, CMake and GTest. No new dependency or art pack.

**Spec:** `docs/superpowers/specs/2026-11-27-heating-up-design.md`.

## Global Constraints

- One activation per player per match, not one per team. Two consecutive credited goals by that same seat are required; the three-goal win condition is unchanged.
- Five seconds of active play to make contact after ignition and ten seconds of active play to fire after capture. The post-catch shot requires a fresh press and release.
- The held player and ball freeze, not the rest of the arena. Release at the existing ball speed cap with no gravity until impact; a wrap portal is not an impact.
- One gray or lit peripheral flame icon per active `P1`–`P4`; keyboard `F` or keypad `0`/`/`, and controller west face button (`X` on Xbox).
- Keep normal match movement, gravity, momentum, and display ratios intact. Work inline on `main`; no staging or committing without explicit authorization.

## Review Focus

- Same-team last touch into its own goal: team score advances but no player earns credit (Task 1).
- A held key spans the capture tick: releasing it does not shoot (Tasks 2–3).
- Shooter releases beside a solid surface or their own hitbox: do not teleport past collision geometry or instantly re-hit their own shot (Task 2).
- Focus or controller is lost while aiming with the key down: preserve the timer, require a new tap after resume (Task 3).
- Close to a corner or near the top portal: keep the countdown on-screen and reserve edge space for stable player labels (Task 4).

---

### Task 1: Attribute consecutive goals and persist charge state

**Modify:** `src/match/match.hpp`, `src/match/match.cpp`, `CMakeLists.txt`. **Create:** `tests/power_shot_test.cpp`.

**Interface:** Add `enum class HeatCharge { Locked, Ready, Spent };` and `std::array<HeatCharge,4> Match::heat_charges`. Add optional seat fields `Match::last_ball_touch` and `Match::last_scorer`, plus `int Match::consecutive_goals`. `reset_match` remains the full rematch reset. An ordinary kickoff clears contact attribution, not the charge ledger or scoring streak.

- [ ] Write `PowerShotCredit.*` against `step`: normal impact records the actual seat; consecutive credited goals by the same seat make only that seat `Ready`; a teammate goal changes the credited seat and begins a new streak at one. Arrange own and untouched goals, and expect the defending segment to decrease, `last_scorer == std::nullopt`, and `consecutive_goals == 0`. Verify `Ready`/`Spent` survive a normal kickoff but not `reset_match`.
- [ ] Run `cmake --build --preset dev` then `ctest --preset dev -R '^PowerShotCredit' --output-on-failure`; expect a compile failure from the missing fields or a failed new assertion.
- [ ] Record last touch where normal impacts are accepted, and record goal credit before score transitions. Preserve the charge ledger and personal streak at nonfinal kickoff; clear last touch. Award only from `Locked`, never upgrade `Spent`.
- [ ] Rebuild and rerun `PowerShotCredit.*`; expect green.

### Task 2: Implement ignite, capture, aim, and straight launch in the match

**Modify:** `src/match/match.hpp`, `src/match/match.cpp`, `src/match/match_clock.cpp`, `tests/power_shot_test.cpp`.

**Interface:** `SeatAction::power_edges` is an ordered `std::vector<PowerEdge>` (`Press` or `Release`). `Match::burn_ticks` holds one timer per seat; `Match::power_aim` is an `std::optional<PowerAim>` with owning seat, frozen facing, elapsed ticks and fresh-tap state. Expose `Vec2 power_aim_direction(const PowerAim&)` and `constexpr int power_burn_ticks = 300, power_aim_ticks = 600`. Keep one authoritative maximum ball-speed constant. Emit `PowerCatch` and `PowerLaunch` events with the shooter seat so interpolation can snap the ball at both discontinuities; no special audio asset required.

- [ ] Write `PowerShot.*` tests for release-only ignition from a valid tap, spend-once even after fizzle, 299/300-step burn boundary, and a catch on contact before expiry. Verify only the catching player and ball stop moving, the other player cannot take the held ball, and a pre-held key's release does nothing. At 599/600 aim ticks expect held then dropped with no launch velocity. A valid fresh release should give `hypot(v.x,v.y) == ball_speed_cap` within tolerance; verify the left sweep mirrors the right sweep, reaches both ±90° endpoints and remains in front. Check no gravity before solid/player contact, no self-rehit, normal gravity following contact, and no special behavior loss on a portal wrap. Verify the goal solver credits an uninterrupted power-shot goal to the launching player.
- [ ] Rebuild and run `ctest --preset dev -R '^PowerShot\\.' --output-on-failure`; expect red before implementation.
- [ ] Consume power edges before the current tick's movement/contact. Count down in active simulation only. Capture before applying an ordinary hit impulse. Anchor to a clear nearby point without moving the shooter into geometry; if beside a wall or platform, fall back to the ball's valid contact position. Clear incompatible old momentum on capture. Freeze shooter facing and use a 120-tick triangle sweep starting at straight ahead. On timeout, drop from the valid held position and resume gravity next tick; on launch, use the same direction function as rendering, rejoin the normal collision solver, and suppress owner contact until separated. A goal cancels current flames/aim without refund.
- [ ] Rebuild, run `PowerShot.*` and `Rally.*`, and require all selected tests to pass.

### Task 3: Wire button edges, pause, and device recovery

**Modify:** `src/platform/input.{hpp,cpp}`, `src/app/game_layer.{hpp,cpp}`, `src/match/match_clock.{hpp,cpp}`, `tests/local_input_test.cpp`, `tests/power_shot_test.cpp`, `README.md`.

**Interface:** Add `LocalButton::Power`; `GameLayer::on_input` forwards both edges for assigned active seats. `MatchClock` buffers ordered edges across zero-tick frames and consumes them once even if one update runs several ticks. Add `void clear_power_taps(Match&)` to clear partial tap state without removing an earned charge, active fire, or held ball.

- [ ] Add `LocalInput.PowerBindings` for `F`, `/`, keypad `0`, and controller west; test both edge types and suppressed repeats. Add `PowerShotInput.*` with press+release before the first fixed tick, an update containing two ticks, and pause/disconnect between aim press and release. Assert no stale fire on resume, unchanged timer while paused, and success from a fresh tap thereafter. Verify fixed-step snapshots snap the ball on catch and release.
- [ ] Rebuild and run `ctest --preset dev -R 'PowerBindings|^PowerShotInput' --output-on-failure`; expect red before wiring.
- [ ] Translate the bindings in the SDL adapter. Forward ordered edges by seat and flush pending and half-complete taps when pausing, losing focus/device, restarting, or changing screens. Preserve active timer and aim state on pause, and handle catch/launch events as interpolation discontinuities. Document the controls and both timers.
- [ ] Run the named tests and `SetupFlow.*`; expect all green.

### Task 4: Show charge, fire, arrow, and countdown

**Modify:** `src/app/game_layer.cpp`, `src/view/arena_view.{hpp,cpp}`, `CMakeLists.txt`. **Create:** `tests/power_view_test.cpp`.

**Interface:** `ArenaFrame` carries one per-seat ready/fire indication and optional aim presentation (owner seat, world direction converted to y-down, remaining seconds). `ArenaView::draw_frame` draws the peripheral charge badges beside the team's meter, fire around burning or aiming sprites, and the local aim arrow with `ceil(remaining_ticks / 60.0)` shown as a small number. Draw the countdown inside the field even when its owner is near a corner.

- [ ] Add a software-renderer test `PowerView.ReadyBadgeAndAimStayInView`: compare a gray and a ready badge for the same stable `P#`; draw an aimed pose near a top/side corner and assert countdown/arrow pixels within the safe viewport. Verify the aim arrow matches the simulation direction after converting y-up to y-down.
- [ ] Rebuild and run `ctest --preset dev -R '^PowerView' --output-on-failure`; expect red before drawing is in place.
- [ ] Draw small team-colored flame icons at the periphery, gray when unavailable, and visible fire around the activated character. Reuse existing primitive and pixel glyph drawing. Keep goal meters and score overlays readable, and avoid adding asset or audio dependencies.
- [ ] Run the full `ctest --preset dev --output-on-failure` suite. Check 16:9 and 4:3, an individual two-goal streak, fizzle, a caught shot and the aiming timeout in the playable build. Record any checks not exercised interactively.
