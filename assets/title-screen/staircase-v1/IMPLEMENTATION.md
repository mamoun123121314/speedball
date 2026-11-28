# Implement the Speedball title screen

Reproduce `title-screen-preview.gif` using the supplied PNGs. All paths below are relative to `assets/title-screen/staircase-v1/`. Read `animation.json` as the source of truth for frame rectangles, timing, and title placement.

## Recommended: complete frames

1. Preload `frames/title-00.png` through `frames/title-03.png` when entering the title screen. Each is **1280 × 720** and already includes the hovering **SPEEDBALL** title, characters, staircase, and animated effects.
2. Display frames in order **0 → 1 → 2 → 3 → 0**, holding each for **350 ms**. The loop lasts **1.4 seconds**. Replace the whole image each time; preserve the same destination rectangle. Use hard frame changes to match the approved preview.
3. Advance using elapsed time rather than counting rendered frames. Reset elapsed time on title-screen entry; keep animation running while the menu is open.

```cpp
// Framework-neutral C++ pseudocode. dtSeconds is elapsed time this update.
elapsedMs = std::fmod(elapsedMs + dtSeconds * 1000.0, 1400.0);
const int frameIndex = static_cast<int>(elapsedMs / 350.0);
DrawTexture(frames[frameIndex], sceneDestination);
DrawMenuUI(); // Draw buttons/prompt after the artwork.
```

The complete frames already contain the logo. Render the separate logo only when using the alternative below. Load textures once, retain them for the screen's lifetime, and release them through the engine's normal asset lifecycle.

## Alternative: separate title layer

Use `scene-frames/scene-00.png` through `scene-03.png` with the same frame index. Then alpha-blend `speedball-logo.png` at **x = 320**, **y = [40, 38, 40, 42][frameIndex]**, using its native dimensions. These are top-left coordinates on the 1280 × 720 scene. Scale and translate the logo with the scene so the two stay aligned. This reproduces the title's subtle bob while allowing independent UI placement.

## Atlas option and display scaling

`title-screen-atlas.png` contains the complete titled frames in a **2 × 2** grid. Each cell is 1280 × 720; select `(column, row) = (frameIndex % 2, frameIndex / 2)` using integer division. JSON rectangles use a top-left origin; adapt texture UVs to the renderer's convention. Use either the atlas or individual frames.

Clear to black. Preserve the full 16:9 composition with:

```text
scale = min(viewportWidth / 1280.0, viewportHeight / 720.0)
destinationSize = (1280 * scale, 720 * scale)
destinationOrigin = (viewportSize - destinationSize) / 2
```

Use nearest-neighbor filtering and disable mipmaps. At 960 × 720 (4:3), the artwork is 960 × 540 with 90-pixel black bars above and below. Keep all four characters visible. Overlay interactive menu UI in the remaining space using the same viewport transform where appropriate.

## Acceptance checks

- Frame changes occur at 350, 700, and 1050 ms; playback wraps at 1400 ms, independently of rendering FPS.
- The title appears once and bobs slightly; smoke, ember, notes, guitar hand, and tea cup/steam animate.
- The stairs and basketball-sized **SPEED** ball remain stationary.
- Both 16:9 and 4:3 displays preserve proportions and all characters.
- Compare several loops against `title-screen-preview.gif`. Use `title-screen.png` as the static fallback if animation is disabled or unavailable.
