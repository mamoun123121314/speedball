# Jump Orbs and Platform Drops Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make jump orbs usable as single-hit ball deflectors and let players double-tap Down to drop through a floating platform.

**Architecture:** The fixed-tick match owns orb creation, age, and collision; the renderer consumes that same state. Platform drops skip only the player’s supporting platform until clear, using explicit layout metadata. Neither feature changes the input bindings.

**Tech Stack:** C++23, existing fixed-tick simulation and SDL2 renderer, CMake, GoogleTest.

**Spec:** `docs/superpowers/specs/2026-11-28-jump-orbs-and-platform-drops-design.md`

## Global Constraints

- Each orb has a 22-unit diameter and a 1.75-second fade; either team’s orb disappears on its first deflection.
- Orb contacts never add speed, player-hit momentum, or touch credit. Preserve the existing player-contact-before-goal rule.
- Double-tap Down still dives in midair. Floors, goal structures, walls, the next platform down, and all ball/platform collision remain solid.
- Stay local-only. Preserve existing controller settings, all maps, pause semantics, and title/callout work. Do not commit or push without a request.

## Review Focus

- A ball already overlapping a newly spawned orb must be able to exit without a free bounce.
- A player who meets the ball before a nearby orb or goal must keep their touch and save; a speculative orb hit must not pop the orb.
- Pausing at the last orb tick freezes both the visible effect and collision eligibility.
- Dropping through one platform does not skip the platform immediately below it.
- Pressing jump and double-tap Down together on a platform still jumps.

---

### Task 1: Put orb lifetime in the simulation

**Files:** `src/match/match.{hpp,cpp}`, `src/app/game_layer.{hpp,cpp}`, `src/view/arena_view.{hpp,cpp}`, `tests/{rally,setup_flow}_test.cpp`.

**Interfaces:** `struct JumpOrb { Vec2 position; Side side; int age_ticks{}; };` and `std::vector<JumpOrb> Match::jump_orbs`. Share `jump_orb_diameter = 22` and `jump_orb_lifetime_ticks = 105` between simulation and rendering.

- [ ] Add `Rally.NeutralJumpCreatesAnIndependentOrb`: neutral and directional jumps each leave a team-colored orb exactly at their takeoff position, zero age at creation. Add `Rally.OrbExpiryFreezesWhilePaused`: age 104 stays unchanged while paused; the next live tick expires it. Assert kickoff/reset clears the list.
- [ ] Run `uvx cmake --build --preset dev`; expect failure for missing match orb fields. Move orb creation to the existing jump/dive emission in `step`; age existing orbs only during live ticks. Transform positions and ages into `ArenaFrame::jump_circles` from `match_.jump_orbs`, removing the duplicate `GameLayer` list. Preserve procedural effects in the benchmark, jump audio, and the view’s opacity curve.
- [ ] Build and run `uvx --from cmake ctest --preset dev --output-on-failure -R 'Rally|JumpCircles'`; expect pass.

### Task 2: Resolve single-use orb deflection

**Files:** `src/match/match.{hpp,cpp}`, `tests/{rally,power_shot}_test.cpp`.

**Consumes:** `Match::jump_orbs`, `jump_orb_diameter`, and existing `step` and `TickEvents`. **Produces:** `EventKind::OrbDeflection` (ball-only; not an `Impact`).

- [ ] Add `Rally.OrbReflectsFastBallOnceForEitherColor`: an incoming ball at 720 units/s reverses the inward component at the expanded radius, keeps its speed within float tolerance (use a gravity-free straight shot for the assertion), and consumes exactly one orb. Keep the previous touch and hit count; no player `Impact`. Add cases for oblique contact, an initial overlap, and a carried versus launched Heating Up ball.
- [ ] Add `PowerShotCredit.DefenderSavesBeforeOrbAndGoal`: deliver actual ball travel into a defender’s collider before an orb near the goal; assert no score, defender is last touch, orb remains. Add the inverse case: an orb earlier on the path saves or redirects the ball and does not falsely credit someone the original straight-line projection would have hit.
- [ ] Build and run the new cases, expecting red. Add a swept incoming-circle candidate alongside passive boundary candidates for each ball substep, using radius 11 plus the ball radius. Record each actual pre-/post-bounce path segment, its time interval and incoming velocity. Compare player contacts/catches against the traversed segments, not the tick’s start–end chord. Keep proposed orb consumption and passive effects only up to the chosen player contact/catch or finalized goal. Do not consume for starts inside the circle; exact ties favor player contact over an orb. Preserve unmodified behavior for paths without orb interactions unless a regression test requires otherwise.
- [ ] Build and run `uvx --from cmake ctest --preset dev --output-on-failure -R 'Rally|PowerShot|ArenaMaps'`; expect pass.

### Task 3: Drop through one supporting platform

**Files:** `src/match/arena.{hpp,cpp}`, `src/match/match.{hpp,cpp}`, `tests/{rally,match_flow}_test.cpp`, `README.md`.

**Interfaces:** Add `bool droppable{}` to `arena::Box` for authored layout solids. Add `std::array<std::optional<std::size_t>, 4> Match::dropping_through`. Reuse `SeatAction::dive` as the existing double-tap Down edge.

- [ ] Add `Rally.DropThroughLandsOnTheNextPlatform` using an overlapping upper/right and lower/right pair on Four Platforms: the selected player passes the upper platform and lands on the lower; a second player and the ball still land on the upper. Add tests for solid floor and goal-ledge rejection, same-tick Jump priority, and no jump orb on drop. Keep the existing airborne dive test.
- [ ] Build and run those tests; expect the grounded drop to fail. Mark the 3 Default, 3 Three Platforms, 4 Four Platforms, 5 Five Platforms, and 1 Vertical floating platforms as droppable; none on Open. On a grounded dive edge with no jump, select only the contacted platform top (horizontal overlap and bottom within collision tolerance); skip that solid only for that player. Clear the exemption when the player’s body is separated and do not allow an edge/underside bypass from a fresh request. Do not change rendering geometry or ball/platform sweeps.
- [ ] Document the orb and double-tap Down behaviors in `README.md`. Run `uvx cmake --build --preset dev` and `uvx --from cmake ctest --preset dev --output-on-failure`; expect zero failures. Verify all three behaviors in a live demo if possible, noting any physical-controller or Pi checks not performed.
