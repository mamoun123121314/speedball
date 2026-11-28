# Character sprites

The active set is `characters/`: 24 poses per character, exported in both directions.

```
assets/sprites/
  characters/<character>/
    sheets/          PNG sheets with matching JSON beside each image
    frames/right/    Individual 128 × 128 PNG frames
    frames/left/     Mirrored individual frames
    previews/        Idle, walking and jumping GIFs
    static/          Original approved design at sprite size
  archive/12-frame/  Earlier animation version, retained for reference
  IMPORT-24-FRAME.txt
art/characters/
  <character>/concept.png
  concept-prompts.txt
  animation-24-frame-prompts.txt
```

Use the 768 × 512 sheets with a 6-column × 4-row grid of 128 × 128 cells.
Frames 0–3: idle; 4–15: walk; 16–23: jump/landing. Walk defaults to 20 fps.
See IMPORT-24-FRAME.txt for pivots, timings and state mapping.
PNG filenames referenced by each JSON are unchanged and remain beside the JSON.
GIF previews are for review; use PNGs in the game. No engine integration is included.
