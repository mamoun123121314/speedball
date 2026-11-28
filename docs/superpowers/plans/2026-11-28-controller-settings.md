# Controller Settings Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Let players verify connected controllers and save separate Jump and Heating Up bindings for `P1`–`P4`.

**Architecture:** The SDL adapter reports controller lifecycle and physical button edges alongside fixed menu actions. A slot-keyed binding store and a settings screen owned by `GameLayer` decide whether an edge navigates, captures, or plays a game action. Storage is local and optional; the headless tests inject a path.

**Tech Stack:** C++23, SDL2, CMake, GoogleTest, existing nlohmann JSON dependency.

**Spec:** `docs/superpowers/specs/2026-11-28-controller-settings-design.md`

## Global Constraints

- No key rebinding, analog calibration, OS pairing or new dependency.
- Keep keyboard bindings and fixed controller Confirm/Back/Start and menu directions unchanged.
- Defaults are bottom face button for Jump and left face button for Heating Up. Persist by displayed player number, not lineup index or SDL ID.
- Keep existing title navigation, pause aspect control, pause timing and roster repair. Do not commit or push without a request.

## Review Focus

- Two identical unjoined pads remain distinguishable during hotplug (Task 1).
- A corrupt slot does not erase valid neighbors (Task 2).
- A replacement pad inherits the displayed slot's bindings even after team ordering (Task 3).
- A cancel press used during capture does not also resume the match (Task 3).
- Leaving settings with a held button does not trigger gameplay on release (Task 3).

---

### Task 1: Carry physical button and connection information

**Files:** `src/platform/input.{hpp,cpp}`, `tests/{local_input,virtual_controller}_test.cpp`.

**Interfaces:** Extend `LocalInputEvent` with trailing `std::optional<PadButton> pad_button` and `std::string device_name` (default empty). Add `LocalButton::{ControllerConnected,Unmapped,ControllerSettings}`. `PadButton` uses positional names (`South`, `East`, `West`, `North`, `LeftShoulder`, `RightShoulder`, `LeftStick`, `RightStick`, `Start`, plus other SDL digital buttons needed for display).

- [ ] Write `VirtualController.IdenticalPadsReportDistinctIdsAndRawActivity`: two same-name virtual pads emit distinct connect IDs; a bumper produces down/up for one ID; detaching an unjoined pad emits only its disconnect. Update harness assertions to separate lifecycle from existing fixed menu events.
- [ ] Build and run `ctest --preset dev -R 'VirtualController|LocalInput' --output-on-failure`; expect missing API or failed event assertions.
- [ ] Emit each recognized SDL digital press/release once with its physical position, reusing the existing fixed action for mapped buttons. Report unmapped buttons without a legacy action; map top face and keyboard F1 to `ControllerSettings` without changing other controls. Include raw D-pad activity without generating duplicate merged direction edges. Emit connection events only after opening a unique instance successfully.
- [ ] Rebuild and rerun the filtered suites; expect existing menu and stick/D-pad assertions plus the new assertions to pass.

### Task 2: Store four independent binding pairs

**Files:** new `src/app/controller_bindings.{hpp,cpp}`, new `tests/controller_bindings_test.cpp`, modify `CMakeLists.txt`.

**Interfaces:** `enum class ControllerAction { Jump, Power }; struct ControllerBinding { PadButton jump{PadButton::South}; PadButton power{PadButton::West}; }; using ControllerBindings = std::array<ControllerBinding, 4>;` Provide `bool bind_button(ControllerBinding&, ControllerAction, PadButton)`, `ControllerBindings load_controller_bindings(const std::filesystem::path&)`, and `bool save_controller_bindings(const std::filesystem::path&, const ControllerBindings&)`.

- [ ] Write round-trip and invalid-input tests: `P2` keeps its bumper remap while the other slots stay default; a corrupt file defaults all slots; an invalid or duplicate pair defaults only that slot; binding Start or an already-used button fails without mutation; saving to an unwritable path returns false.
- [ ] Build; expect missing binding API. Implement version `1` JSON using canonical string names, validate each pair independently, and report write failures without tearing down gameplay. Use a sibling temporary file and safe replacement; do not truncate the previous file on write failure. Wire CMake to the existing JSON target.
- [ ] Build and run `ctest --preset dev -R ControllerBindings --output-on-failure`; expect pass.

### Task 3: Route settings input and render the screen

**Files:** `src/app/game_layer.{hpp,cpp}`, `src/app/benchmark.cpp`, `src/platform/input.{hpp,cpp}`, `src/view/{arena_view,title_screen}.{hpp,cpp}`, `tests/setup_flow_test.cpp`, `tests/virtual_controller_test.cpp`, `README.md`.

**Interfaces:** Add optional preference-file input to `GameLayer`'s constructor, defaulting to no file for tests; provide `std::optional<ControllerSettingsFrame> GameLayer::controller_settings_frame() const` for rendering. Add `std::optional<std::filesystem::path> controller_preferences_file()` at the SDL boundary for the production launcher.

- [ ] Write GameLayer/virtual-pad cases for title and pause entry, unjoined roster activity, P2 remapping after team reordering, replacement controller joins, both remapped Power edges, duplicate button retry, disconnect cancellation, keyboard/vacant slot refusal and cancel with Start without resuming. In a separate case, hold a capture button through closing settings; assert no action until a new press.
- [ ] Build and run `ctest --preset dev -R 'ControllerSettings|VirtualController|SetupFlow|PowerShot' --output-on-failure`; expect the new flow to fail.
- [ ] Route the raw controller edge after slot lookup using `lineup.seats[seat].player - 1`. Use fixed menu actions outside gameplay. Keep the settings screen's modal input consumed, while still updating connection state and forwarding disconnects to roster handling. Clear gameplay buffers on entry/exit and suppress release-only actions after capture. Leave the match paused on close and preserve its music scene. Use SDL preferences path `controller-bindings.json`; inject explicit temporary paths for round-trip flow tests.
- [ ] Show title/pause entry hints, connected-device list with distinct IDs/activity, slot controls with current labels, capture/conflict/save status and reset. Route settings drawing ahead of title/arena drawing in `benchmark.cpp`; keep it in the existing viewport. Document usage in `README.md`.
- [ ] Run `uvx cmake --build --preset dev` and `uvx --from cmake ctest --preset dev --output-on-failure`; expect all suites to pass. Inspect the screen at 4:3 and 16:9. Record real-controller and restart playtest results separately from virtual tests; do not claim hardware coverage unless performed.
