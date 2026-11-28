# Ball-hit sound candidates

Audition A, B, and C at the same playback volume. All files are mono, 48 kHz, 16-bit PCM WAV. Candidates A–C have peaks at approximately -3 dBFS and short edge fades; the comparison reference retains its decoded level.

| File | Purpose |
| --- | --- |
| `00-reference-16-to-17.wav` | Exact requested second, decoded to mono WAV for comparison. |
| `01-reference-tight.wav` | **A:** shortened recording-derived hit, from 16.115–16.515 s; 70 Hz high-pass and 6.5 kHz low-pass. Surrounding gameplay sounds may remain. |
| `02-synth-round.wav` | **B:** original synthesized rounded impact with fast descending pitch, low body and a small noise attack; 360 ms. |
| `03-synth-sharp.wav` | **C:** original synthesized brighter, quicker impact; 260 ms. |
| `audition-A-B-C.wav` | A twice, then B twice, then C twice, separated by silence. |

Reference: `soundtrack/sample_references/DeathBall game play [aeIkB0Uw2kM].mp3` at 00:16–00:17. B and C contain no sampled recording audio; they are synthesis studies guided by the reference's measured attack and falling frequency structure. A is a processed excerpt, not an isolated source stem.

These candidates were checked for format, duration, peak level, clipping and clean endpoints. Audio listening was unavailable during creation; choose by audition before integration. No sound has been wired into gameplay.

Once selected: preload the WAV, play once on a new player–ball collision, and let repeat collisions overlap within a bounded voice pool. Keep mixing headroom when multiple players hit the ball. Derive intensity from collision speed; avoid triggering every physics tick while contacts persist.
