# Speedball Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Ship a shared-screen arcade match from seat selection through rematch, preserving the reference art at 30 fps on Pi 3 in 2v2.

**Architecture:** A fixed-tick match library owns physics and scoring without a window. A focused Hazel runtime hosts a game layer; an SDL adapter draws sprites, translates physical devices to seat actions, and plays sound. Validate that rendering path on Pi 3 with a scripted workload before building out the rules and menus.

**Tech Stack:** C++23, CMake, Conan, GTest, pinned Hazel runtime subset, SDL accelerated 2D and MP3-capable mixer, GitHub Actions and Linux Docker images.

**Spec:** `docs/superpowers/specs/2026-11-27-speedball-design.md` (read alongside this plan).

## Global Constraints

- Local 1v1 and 2v2 only. Online multiplayer is permanently out of scope.
- One shared three-segment meter per team. Players pass through each other. Gravity acts on the ball. Smog limits player movement to 25%; the ball is unaffected.
- Up to two simultaneous seats on one keyboard; each other seat uses a distinct controller.
- One arena, square pixels, both goals visible in 4:3 and 16:9. Target **30 fps in a full 2v2 match while preserving the reference look** on Pi 3.
- macOS, Windows and Raspberry Pi Linux (3/4/5); no editor, Mono, or desktop shader SDK requirement. Follow `.agents/CODING_STYLE.md`.

## Review Focus

- Minimized or zero-size window: skip presentation without dividing by zero or changing world geometry (Task 1).
- Running the installed executable from a different directory: still find the active sprite pack (Task 2).
- Fast diagonal shot just outside the goal mouth: hit the wall, never score through the post (Task 3).
- Controller disappears during a scoring dissolve: retain score and timer, resume without repeating death or goal (Tasks 4–5).
- Only one MP3 is available: continue playing rather than hanging while trying to avoid repeats (Task 6).

---

## File and verification conventions

The paths under each task are the planned file map, not existing runtime modules. Public match types use `namespace speedball`; fixtures can arrange state directly. `CMakePresets.json` will define configure/build/test presets named `dev`, explicit build directory `build/dev`, using a Conan-generated toolchain and Release configuration on all hosts. The common local loop is `conan install . -of build/deps -s build_type=Release -s compiler.cppstd=23 --build=missing`, `cmake --preset dev`, `cmake --build --preset dev`, `ctest --preset dev --output-on-failure`. Use a detected host profile locally and explicit locked profiles in CI. At each task run its filter **before** implementation (new assertion fails or named interface is missing), then rebuild and run it again (all selected tests pass; zero selected is not a pass). Keep each task reviewable; do not stage or commit without authorization.

### Task 1: Launch a Hazel layer with a portable, fitted viewport

**Files:** `CMakeLists.txt`, `CMakePresets.json`, `conanfile.py`, `.gitignore`, `cmake/HazelRuntime.cmake`, `cmake/patches/hazel-runtime.patch`, `src/app/main.cpp`, `src/platform/window.{hpp,cpp}`, `tests/window_test.cpp`.

**Interface:** `Rect fit_viewport(Size drawable, Size arena)` returns an empty rect for a non-positive dimension. `int run_game(Hazel::Layer& layer)` owns the SDL window, routes Hazel events/updates, and exits cleanly on close. Keep SDL handles out of the layer interface.

- [ ] Write `Viewport.*`: for a 320×180 logical field, `EXPECT_EQ(fit_viewport({640,480},{320,180}), (Rect{0,60,640,360}));` and expect `{0,0,640,360}` for 640×360; `EXPECT_EQ(fit_viewport({0,0},{320,180}), Rect{});`.
- [ ] Add the test target and run the common loop with `ctest --preset dev -R Viewport`; confirm the missing viewport implementation is the failure.
- [ ] Build just the Hazel layer/events/orthographic camera subset from upstream `1feb70572fa87fa1c4ba784a2cfeada5b4a500db`. Document checkout of that revision under `extern/Hazel` for a clean build; verify revision during configure. Apply any portability patch to a **build-tree copy**, not the nested checkout. Supply headers/libraries through Conan where needed. Implement the viewport and attach/update/detach one test layer. Do not build Hazel's stock `Application`, editor or RenderCommand backend.
- [ ] Rebuild, rerun `Viewport`, then run the `speedball` executable on a desktop: resize, minimize, restore and close. Expect centered, unstretched content, no crash and normal exit.

### Task 2: Draw the worst-case scene and measure it on Pi 3

**Files:** `src/view/arena_view.{hpp,cpp}`, `src/view/sprites.{hpp,cpp}`, `src/app/benchmark.{hpp,cpp}`, `tests/assets_test.cpp`, `docs/pi-performance.md`; extend main and CMake install rules.

**Interface:** `ArenaFrame` holds poses and facing for up to four seats, ball position, team meters, and transient effect instances. `void draw_frame(const ArenaFrame&)` consumes this presentation state. `--benchmark-goalmouth` drives it from a repeatable script rather than live gameplay. `--check-assets` checks installed sheets/metadata and exits without a display.

- [ ] Write `Assets.ActiveSheets` to check all four characters, two facings, 24 in-bounds frames per sheet and the documented `(64,116)` foot anchor. Write `Assets.InstalledFromOtherCwd` to launch the installed binary from a temporary directory; `EXPECT_EQ(exit_code, 0);`. Run `ctest --preset dev -R Assets` red.
- [ ] Stage active sheets and JSON with the executable. Draw the three reference platforms, grass, wrap openings, smog, opposite-colored goal edges/meters, skulls, ball and anchored sprites. Reuse a bounded set of blended textures for auras, rings, trails and red fragments. Render a low-resolution scene then fit the viewport from Task 1. Add both aspect settings and nearest-neighbor filtering.
- [ ] Rebuild and rerun `Assets`. Run the installed benchmark at 16:9 and 4:3 on an accelerated Pi 3 graphical session. After warmup, sample a minute of repeated four-seat rallies and dissolves, logging renderer, output size, presented frames, p95 and worst frame times. Compare captures against `references/images/map_reference_1.png` and detail crops.
- [ ] Record hardware, OS, display modes and results in `docs/pi-performance.md`. Gate on p95 ≤33.3 ms during active play, no sustained slowdown, and legible effects in both modes. **If no Pi is available, mark the gate pending**; neither CI nor a desktop run passes it. Fix rendering bottlenecks before increasing content scope.

### Task 3: Play a headless rally

**Files:** `src/match/arena.{hpp,cpp}`, `src/match/match.{hpp,cpp}`, `tests/rally_test.cpp`.

**Interface:** `Match make_match(Mode mode)` creates 1v1 or 2v2 kickoff; `TickEvents step(Match&, const std::array<SeatAction,4>&)` advances one 1/60-second tick. `SeatAction` carries signed horizontal input and a jump edge. Match coordinates are y-up; velocities are world units/second. Return ordered jump, impact and wrap events; never publish SDL or Hazel types. Use the same arena dimensions and openings for drawing and collisions.

- [ ] Write `Rally.*` with arranged states: `EXPECT_LT(falling.ball.velocity.y, 0);`, `EXPECT_GT(chain_hit_speed, walk_hit_speed);`, `EXPECT_NEAR(smog_distance, open_distance * 0.25f, epsilon);`. Compare matched multi-tick smog/open runs, including ball travel unchanged and player movement restored on exit. Overlap teammates and opponents without ball contact and compare their motion to isolated runs.
- [ ] Add cases for resting on each platform, wall bounce, repeated airborne jump edges, rising and falling portal transits for both body types, one hit on sustained contact and a shot just outside the slot (`EXPECT_EQ(goal_count, 0);`). Run `ctest --preset dev -R Rally` red.
- [ ] Implement the small arena solver in `src/match`: gravity, traction, velocity-preserving boosts, player/ball impulse, solid platforms, smog-adjusted motion, swept crossings and ordered contact transitions. Do not create player/player contacts. Reserve goal transitions for Task 4; expose the ball's valid goal crossing as an event.
- [ ] Rebuild and rerun `Rally`; inspect a scripted walking tap and chain-jump strike via the Task 2 presenter before tuning constants.

### Task 4: Finish a match, pause and restart

**Files:** extend `src/match/match.{hpp,cpp}`; create `src/app/game_layer.{hpp,cpp}`, `tests/match_flow_test.cpp`.

**Interface:** add match phase `Playing`, `Dissolving` or `GameOver`, pause state independent of phase, two meters and a winner. `void set_paused(Match&, bool)`; `GameLayer` runs fixed ticks, drains `TickEvents` once, and presents interpolated `ArenaFrame`s. Snap discontinuities at wraps and restarts.

- [ ] Write `MatchFlow.*` for both modes and alternating scores, own goals and repeated overlap. Score three times on one side: `EXPECT_EQ(defending_segments, 0); EXPECT_EQ(phase, Phase::GameOver);` only after the third dissolve. After earlier dissolves expect centered stationary ball, cleared player velocity and correct meters. Test pause halfway through a dissolve: no timer advance or duplicate events, then resume from the saved timer.
- [ ] Replay identical tick-indexed actions grouped into 30 and 60 rendered frames per second: `EXPECT_EQ(result30, result60);` for score, phase and final poses. Include a jump on a frame with two ticks and one on a frame with no tick; each must jump once. Run `ctest --preset dev -R MatchFlow` red.
- [ ] Implement score latch, red dissolve on every defending seat, kickoff and game-over transitions. Add capped catch-up, edge buffering, pause flushing and rematch reset. Show `GAME OVER` with winning team. Replace scripted benchmark state with real match state for normal play; keep benchmark mode for regression comparisons.
- [ ] Rebuild and rerun `MatchFlow`; watch one complete match and rematch. Confirm both meters and all defenders agree with the headless events.

### Task 5: Seat local players and recover from device loss

**Files:** `src/input/seats.{hpp,cpp}`, `src/platform/input.{hpp,cpp}`, `src/app/lobby.{hpp,cpp}`, `tests/seats_test.cpp`; connect the layer from Task 4.

**Interface:** `Lobby` owns assignments by seat, not enumeration order. `bool join(Lobby&, DeviceId, Team)` reserves a free seat; `bool ready(const Lobby&)` requires balanced, filled teams with character selections. Use two logical keyboard IDs and stable per-connection gamepad IDs. Lobby passes a fixed array of `SeatAction` to `step`.

- [ ] Write `Seats.*`: `EXPECT_FALSE(join(lobby, already_assigned_pad, other_team));`; verify 2 keyboard + 2 pads, 1 + 3 and 0 + 4 can start 2v2, no third keyboard seat, no early kickoff, duplicate characters allowed. Disconnect a pad during a dissolve and check score unchanged, paused timer, vacant seat named, and no stale jump on rejoin. Run `ctest --preset dev -R Seats` red.
- [ ] Implement join, team/character selection, ready/pause/rematch screens, per-seat marker and mapped controller actions. Supply two disjoint keyboard layouts, show bindings in the lobby and clear held/edge state on disconnect or loss of focus. Reassignment must not silently transfer control to another occupied seat.
- [ ] Rebuild and rerun `Seats`; play a mixed-device 2v2 and unplug/rejoin one device before release sign-off.

### Task 6: Hear every hit and shuffle the supplied soundtrack

**Files:** `src/audio/playback.{hpp,cpp}`, `tests/audio_test.cpp`, `assets/audio/README.md`, runtime SFX under `assets/audio/sfx/`; wire events and install rules.

**Interface:** `Playlist` owns tracks and shuffle state; `std::optional<TrackId> next_track(Playlist&)`. `void play_events(std::span<const MatchEvent>)` maps jump, impact, goal and death to independently mixed cues once per event.

- [ ] Write `Audio.*`: empty playlist yields no track, one track returns twice without blocking, a three-track bag yields three distinct IDs before refill with no repeat across the boundary. Two presentations of the same paused snapshot produce no extra sound. Run `ctest --preset dev -R Audio` red.
- [ ] Implement shuffle with a seeded generator for tests; use supplied MP3s only, allow the music directory to be empty and document where they go. Supply four short original effects, connect the mixer to live events, and keep playback failures from ending a match.
- [ ] Rebuild and rerun `Audio`; on a real output device listen to concurrent music and effects, then remove music and verify the game still starts with effects.

### Task 7: Build, install and qualify releases

**Files:** `.github/workflows/test.yml`, `ci/linux.Dockerfile`, `ci/profiles/`, `ci/locks/`, `docs/release-checklist.md`, `README.md`; finish CMake packaging and benchmark reporting.

**Interface:** All jobs use the common CMake targets, installed `--check-assets`, and CTest. Production install includes runtime libraries and assets, not the editor, archive, concept art or screenshots.

- [ ] Add CI install/launch checks first: configure from a clean checkout with the pinned Hazel source, install to an empty stage, switch working directory and invoke the installed binary with `--check-assets`. Verify an omitted sheet makes this check fail with its path.
- [ ] Run the complete GTest suite and installed smoke on native Windows and macOS, plus Debian and Ubuntu Docker jobs, including at least one ARM64 Linux run. Use native ARM or QEMU buildx for CPU coverage, pin image/dependency inputs and lock each supported profile. Record native architectures and OS versions actually tested rather than inferring older OS support.
- [ ] Re-run with intact assets and require every job to build the executable, find tests, pass them and load installed assets. Document clean installation, controller layouts, music path and platform limitations.
- [ ] Run full 2v2 through rematch on real Pi 3/4/5, Mac and Windows, including aspect changes, pause, audio and controller reassignment. Exercise 8BitDo, PlayStation and Xbox mappings. Repeat Task 2 timing with real simulation and audio active; record catch-up ticks and visual evidence. Record unavailable hardware or tracks as pending, not passed. Release only against the verified matrix.
