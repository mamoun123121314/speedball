# Goalmouth rendering benchmark

**Raspberry Pi 3 hardware gate: pending.** The benchmark is a scripted rendering workload, not a live match. It exercises four animated characters, both team trails and rings, goal smog, the ball and a periodic scoring dissolve. There is no simulation catch-up or audio to measure yet.

On a Pi 3 running 64-bit Raspberry Pi OS with an accelerated graphical session, run the installed binary once for each aspect mode:

```sh
speedball --benchmark-goalmouth --aspect=16:9
speedball --benchmark-goalmouth --aspect=4:3
```

Each run warms up for five seconds and then samples presentation intervals for one minute. Keep the window visible and focused; only a `complete` result covers the full sample. Record the Pi model, OS, display mode, actual drawable size, selected renderer, frame count, p95 and worst interval. Compare the scene with `references/images/map_reference_1.png` and the detail crops in both modes. The acceptance target is p95 at or below 33.3 ms during active play with no sustained slowdown and readable effects. Repeat with real 2v2 simulation and audio before qualifying a release.

## Desktop smoke measurements

Mac16,10, arm64, macOS 15.5, SDL Metal:

| Output | Frames | p95 interval | Worst interval |
| --- | ---: | ---: | ---: |
| 960×540 (16:9) | 3,601 | 17.02 ms | 21.94 ms |
| 640×480 (4:3) | 3,601 | 17.14 ms | 23.78 ms |

These verify the desktop benchmark runs in both modes; they do not establish visual fidelity or Pi performance.
