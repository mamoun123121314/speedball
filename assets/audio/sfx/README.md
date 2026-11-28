# Approved gameplay sound effects

The user selected these sounds. Preserve their audio unchanged.

| Event | File | Selected candidate | Duration |
| --- | --- | --- | --- |
| Player jumps | `player-jump.wav` | A — reference-tight | 400 ms |
| Player collides with / hits the ball | `player-ball-hit.wav` | B — synth-round | 360 ms |
| Player dies / dissolves | `player-death.wav` | B — death audition, synth-dissolve | 2900 ms |

All three files are mono 48 kHz, 16-bit PCM WAV, peaking at approximately -3 dBFS. The jump sound is derived from the supplied recording; the ball-hit and death sounds are synthesized.

## Implementation mapping

- Preload all three WAVs when gameplay audio initializes.
- Play `player-jump.wav` once when a jump is actually applied, including each accepted midair chain-jump. Raw button presses in menus or during pause should not trigger it.
- Play `player-ball-hit.wav` once when a new player–ball contact produces an impact. Debounce persistent contacts so the sound does not repeat every physics tick. Allow a later separated collision to trigger again.
- Play `player-death.wav` once on entry to the death/dissolve state, rather than each animation frame. For simultaneous team deaths, use one shared cue or attenuated per-player voices to avoid stacking loud copies.
- These selections apply to all four characters and both teams. Wall–ball collisions do not use the player-hit sound unless separately requested.
- Allow overlapping one-shots through a bounded voice pool; maintain mixer headroom for simultaneous players.

`events.json` records this approved mapping; it is a handoff manifest, not a config already consumed by game code. Playback is integrated through SDL_mixer; simultaneous defenders share one cue. Earlier candidate files remain available for reference; candidate C was not selected.
