# Speedball intro and shared setup lobby

## Intent

Give two or four people on one screen a quick way to join, choose their own team, and see who is playing which character before starting a match. This extends the local-only Speedball design; it does not change match physics, scoring, character abilities, or the permanent exclusion of online play.

## Approaches

- **Chosen: one shared lobby.** After mode selection, players join, assign themselves to teams, browse the same four cards, and lock in their characters without leaving the lobby. This makes changes visible to the whole group and avoids backtracking.
- **Alternative: separate team and character screens.** More room for character descriptions, but changing teams interrupts everyone and sends them back a screen.

## Intro and setup

1. The game opens on `SPEEDBALL`. Any supported keyboard layout or mapped controller can navigate to `1v1` or `2v2` and confirm. The selected mode opens the same lobby with a team capacity of one or two per side. The intro is a title and mode menu, not a video or unskippable sequence.
2. Players join using their own input. Each joined device or keyboard layout gets a stable `P1`–`P4` identifier. Preserve the two existing keyboard layouts; other seats use uniquely assigned controllers. The device that opened the lobby does not get an automatic team assignment.
3. Each player explicitly chooses `PURPLE` or `GREEN`, then navigates the character grid and confirms a pick. A team at capacity cannot be selected, with visible feedback. Proposed: players can unlock and change their own character or team before kickoff; a disconnected input releases its lobby seat so it can be filled again. Cancel from team choice leaves that seat; cancel from an empty lobby returns to mode selection.
4. The lobby has four fixed cards in a 2×2 grid: Layne, Scott, Kurt, and Chris. Each has the supplied sprite and one short description alongside it. Descriptions distinguish appearance and personality, not stats. Proposed copy: Layne — `Leather jacket. Cool under pressure.`; Scott — `Spiked hair. All attitude.`; Kurt — `Oval glasses. Quiet intensity.`; Chris — `Tank top. A commanding presence.` The grid and labels must fit within the existing 16:9 and 4:3 viewport modes.
5. Distinguish browsing from a locked selection with labeled per-player markers. Each locked pick shows a badge such as `P1 · PURPLE`; color is a cue, not the only identifier. Keep the existing duplicate-picks rule: multiple players may lock the same card, which lists all of their badges without covering the portrait or description.
6. Show a `START MATCH` prompt only after both teams are full and all joined players have locked a character. Proposed: require an explicit start action after the final lock so that it cannot accidentally kick off the match. Pass the confirmed team, character and input assignments to the match. Rematch retains the roster; the game-over screen also offers a return to the lobby.

## Verification

Exercise the lobby through its input and state interfaces: balanced 1v1/2v2, duplicate picks with distinct badges, full-team rejection, unlock/change-team/leave, a dropped input before kickoff, and no premature start. Confirm that the final roster controls in-match sprites, death banners and winner names. In the displayed build, check descriptions and stacked badges at both aspect ratios, plus keyboard and mixed-controller navigation. The implementation may choose the exact colors, fonts, layout dimensions and menu bindings, provided the bindings are displayed and the screen can be driven without a mouse.
