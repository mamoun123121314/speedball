# Four-controller integration tests implementation plan

> **For agentic workers:** Use subagent-driven-development or executing-plans for the two checks below.

**Goal:** Prove four standard controllers can independently operate Speedball without keyboard input or hardware.

**Architecture:** Attach four SDL virtual game controllers and set their button/axis states. Pump actual SDL events through `LocalInput::dispatch`, first recording translated events and then driving `GameLayer::on_input`.

**Tech Stack:** C++, SDL2, GTest, CTest.

**Spec:** The two approved checks in the conversation: input mapping/isolation and controller-only 2v2 setup.

## Global constraints

No display, physical device, timing sleeps, fabricated controller events, or new emulator dependency. Keep existing tests. Device instance IDs need not be consecutive or start at zero.

## Review focus

Check release edges, neutral axes, independent held directions, no implicit join on title Start, and correct controller ownership after lineup sorting.

### Task 1: Input mapping and isolation

- [ ] Register `tests/virtual_controller_test.cpp` alongside `tests/local_input_test.cpp` in `CMakeLists.txt`. Create a shared fixture that attaches and opens four virtual joysticks, records their SDL instance IDs and cleans up in reverse attachment order even on assertion failure.
- [ ] In `VirtualController.MappingAndIsolation`, exercise all four D-pad directions, both left-stick axes in both directions and neutral, A/Confirm, B/Back and Start. Assert press and release with the originating instance ID. Interleave matching directions on two pads; releasing one must not release the other.
- [ ] Build `speedball_tests` and run the focused case via CTest.

### Task 2: Controller-only setup

- [ ] In `VirtualController.FourPadsStartTwoVsTwo`, select 2v2 on the title screen, press Start, and verify P1 remains vacant. Join all four pads; alternate team selection and choose four distinct characters. Verify readiness requires locking the fourth player and kickoff needs a separate Start.
- [ ] Assert the four resulting player numbers, teams and characters. Verify ownership behaviorally: moving each pad should move only its assigned seat, including when team packing changes its slot.
- [ ] Run `ctest --test-dir build/dev -R VirtualController --output-on-failure`, then `ctest --test-dir build/dev --output-on-failure` against the rebuilt suite. Report failures and environmental limitations separately.
