# Controller settings and player-slot bindings

## Player experience

Add **Controller Settings** before a match and from the pause menu. Proposed entry: press `F1` on keyboard or the top face button on a controller from the title screen or pause menu; show that shortcut on both screens. Keep existing title navigation and the pause aspect-ratio shortcut. Closing settings returns to the same screen; it never starts or resumes a match. An open settings screen does not advance a paused match or its timers.

### Check connection

Show SDL-detected gamepads with device name, a distinct identifier for this connection, and the assigned player number when known. Show recent button activity so pressing either of two identical devices identifies which row is which. Include controllers that have not joined a player slot, update the list on hotplug, and distinguish “no controller detected” from “controller connected but not joined.” Report what SDL sees, not whether the OS has paired a device or whether its Bluetooth link is healthy.

### Remap a slot

1. Select `P1`–`P4`, then choose **Jump** or **Heating Up**. Display the current assignments and offer **Reset to defaults** for that slot.
2. In a paused match, only the controller occupying that slot can supply the binding. If the slot uses a keyboard or is vacant, show why no controller can capture. Before players join, select a slot and identify the pad to use for editing with a press; this does not join or reserve a gameplay seat.
3. Capture a fresh eligible button press after selection, not the edge that opened the prompt, a held button, or a release. Use the face buttons, shoulder buttons or stick clicks when present on the chosen pad. Leave Start, D-pad, stick directions and analog triggers out of remapping. `Esc` or controller Start cancels a capture without changing the binding. If the proposed button already belongs to the other action, explain the conflict and keep listening without changing either assignment.
4. Confirm successful capture on screen and save the new binding. Defaults are bottom face button for Jump and left face button for Heating Up. Button labels describe physical positions where manufacturer letters differ.

Bindings are **by displayed player number**, not by team, lineup array index, SDL connection ID or controller model. They persist across restarts. A controller that later joins or replaces `P2` uses `P2`'s settings. Keyboard players keep the existing keys, and Confirm/Back/Start and menu directions remain fixed regardless of the bindings. Closing or changing settings clears queued gameplay edges so a remap never triggers a jump or spends a Heating Up charge unintentionally. Controller removal must still reach ordinary roster and pause handling, including during a capture.

## Approaches

Chosen: show detected pads in a separate connection check and choose the player slot first when editing. This matches the durable settings key and lets players identify any pad without changing settings. Alternative: select a physical pad in the connection list, then choose where to save its mappings. That adds a handoff where one player's configuration could be stored in another slot and implies a hardware identity that may not persist.

Keep existing SDL mappings for menus and direction handling. Carry the raw controller button edges to the settings/gameplay logic, which can distinguish navigation from capture or game actions using the current screen and player number. This avoids changing SDL mappings globally or disturbing input from identical controllers and keyboards.

## Storage and checks

Use a small versioned file in the platform user preference directory (`SDL_GetPrefPath`), not in the install directory. Missing values and invalid bindings fall back to defaults per slot; failure to save should leave the game playable and show that changes could not be persisted. No key rebinding, analog calibration, OS pairing or new dependency in this change.

Cover multiple identical virtual pads, identifying and unplugging an unjoined pad, per-slot saves and reloads, reordering by team and replacing a controller, duplicate/reserved button rejection, and safe cancel/resume without game input leaking. Verify both Heating Up press and release follow the remapped button; keep existing menu, keyboard, pause, and lobby flows covered. Playtest real USB/Bluetooth controllers separately from SDL virtual-device tests.
