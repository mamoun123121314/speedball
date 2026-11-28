RETRO CHARACTER ANIMATION PACK — v1

Four characters, preserving the approved black/white/purple designs.
Format: transparent PNG sheets and individual transparent PNG frames.
Each character has 12 authored poses, plus mirrored versions for left-facing movement.
Total: 48 authored poses / 96 exported directional frames, 8 sheets, 8 JSON atlases.

IMPORT
Each sheet is 512 x 384 pixels, arranged in 4 columns x 3 rows.
Slice into 128 x 128 cells, zero spacing and zero margin.
Use nearest/point texture filtering, no mipmaps, and lossless textures.
All frame coordinates in JSON start at the top-left.
Anchor: x=64, y=116 pixels from the top-left (normalized 0.5, 0.90625).
For a bottom-origin pivot this is (0.5, 0.09375).
Use a stable gameplay collider independent of the visible pose.
Right-facing and left-facing sheets use identical frame order. Left is a mirror,
so handedness/accessories mirror too. Alternatively import only right and flip in-engine.
The JSON uses a common frame-rectangle atlas structure and frameTags; animations
and pivotPixels are additional descriptive fields. Engine import support varies;
manual grid slicing works without the JSON. No specific engine project was tested.

FRAME MAP — zero-based, left to right then top to bottom
0 idle_0         1 idle_1        2 walk_0       3 walk_1
4 walk_2         5 walk_3        6 walk_4       7 walk_5
8 crouch         9 rise         10 apex        11 fall

PLAYBACK STARTING POINTS
Idle: frames 0,1 at 4 fps, looping.
Walk: frames 2–7 at 10 fps, looping. Tune playback to horizontal speed.
Jump: use frame 8 for ~80 ms as optional anticipation; then frame 9 while rising,
frame 10 near the apex, and frame 11 while falling. Landing: frame 8 for ~80 ms,
then idle or walking. Reuse of frame 8 for landing is intentional.
Jump height, speed, acceleration, gravity, collisions and world movement belong
to game physics. Do not loop the four jump poses on a fixed timer for gameplay.
The GIFs preview poses only; they do not demonstrate a tuned physics controller.

FILES
<character>-right.png / -left.png: importable sheets.
Matching JSON: rectangles, durations, frameTags and suggested state mapping.
frames/: individual 128 x 128 PNGs.
preview-idle.gif, preview-walk.gif, preview-jump.gif: visual previews, not import assets.
approved-static.png: the original approved design exported into a 128 x 128 cell.

ART AND VALIDATION
Animation poses were created with the built-in image generation tool, then sliced,
aligned, palette-limited, and mirrored for export. Minor frame-to-frame drawing
variation remains; this is a first animation pass for in-game testing and polish.
The movement reference was DeathBall Arcade gameplay:
https://www.youtube.com/watch?v=g_xM9Qi2fjc
This pack covers idle, walk, jump and landing poses. The video's slide/dive/bubble
mechanics are not included in this movement set.

All PNG dimensions, alpha transparency, atlas rectangles, directional mirrors,
nonempty frames and sheet-to-frame correspondence were checked during export.
