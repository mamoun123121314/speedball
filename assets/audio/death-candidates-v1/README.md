# Death sound candidates

Reference: `soundtrack/sample_references/DeathBall game play [aeIkB0Uw2kM].mp3`, 00:33–00:37.

| Candidate | File | Duration | Design |
| --- | --- | --- | --- |
| A | `01-death-reference-clean.wav` | 4.0 s | Recording-derived excerpt, filtered below 45 Hz/above 8 kHz, with a clean fade. May retain other sounds from the gameplay mix. |
| B | `02-death-synth-dissolve.wav` | 2.9 s | Original synthesized repeating rising pitch sweeps with harmonic buzz and a fading tail. |
| C | `03-death-synth-fragments.wav` | 1.25 s | Original synthesized initial impact followed by descending scattered electronic fragments. |

`audition-A-B-C.wav` plays A, B, then C once each, with one-second gaps. `00-reference-33-to-37.wav` is the requested four-second reference decoded to mono for comparison.

All files are mono, 48 kHz, 16-bit PCM WAV. Candidate peaks are approximately -3 dBFS; the reference retains its decoded level. B and C contain no sampled recording audio. Audio playback was unavailable during creation; these are audition candidates guided by waveform/spectrum analysis. Formats, durations, clipping and fade endpoints were checked.

No death sound has been selected or integrated. The previously approved jump (A from the ball-hit session) and player–ball-hit (B from that session) assets are unchanged. These new A/B/C labels apply only to this death-sound audition.

For integration after selection, trigger on the transition into a player's death/dissolve state, once per event rather than every animation frame. For simultaneous team deaths, consider one shared cue or reduced per-player gain to avoid stacking loud copies. Do not delay gameplay reset solely to finish the sound unless that timing is a deliberate design choice.
