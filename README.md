# Speedball

A local shared-screen 2D arcade game in development. Choose 1v1 or 2v2 on the animated title screen, then press Start or Enter to open the shared lobby and choose a team and character.

## Build locally

Install a C++23 toolchain, CMake 3.23+, Conan 2, Git, and a Make-compatible build environment. The checked-in `dev` preset uses Unix Makefiles.

If `extern/Hazel` is missing, fetch the pinned engine checkout (its nested submodules are not needed for the runtime subset):

```sh
git clone https://github.com/TheCherno/Hazel.git extern/Hazel
git -C extern/Hazel checkout --detach 1feb70572fa87fa1c4ba784a2cfeada5b4a500db
```

Then run:

```sh
conan profile detect
conan install . -of build/deps -s build_type=Release -s compiler.cppstd=23 --build=missing
cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure
./build_and_run.sh
```

Run `conan profile detect` only if you do not already have a Conan profile. After configuring once, run `./build_and_run.sh` to rebuild and launch Speedball. It opens a separate process when Python 3 is available and runs in the foreground otherwise. The script forwards game arguments, for example `./build_and_run.sh --aspect=4:3`. On macOS, you can also open `build/dev/Speedball.app` directly. Launch the game in a graphical session with an accelerated SDL renderer. Speedball starts in 4:3 by default. Use `--aspect=16:9` to start in widescreen, or press Left/Right in the pause menu to switch between 4:3 and 16:9 without restarting the match. See [Pi performance](docs/pi-performance.md) for the separate scripted four-player benchmark and hardware checklist.

## Audio

The supplied title track loops on the title screen. The game-over track plays once when the final banner appears. Jumps, player–ball impacts and deaths use the approved WAVs. The supplied *Meteora* 8-bit edit loops in the character-select lobby. At kickoff, gameplay switches to a shuffle of every MP3 in `soundtrack/music`. Each track gets one turn per cycle; the next cycle uses a different order. Pausing suspends the current track, and your place in the shuffle carries through rematches until you quit the app. Gameplay tracks use fixed, per-track gains based on measured integrated loudness (−24 LUFS target, −4 dBTP music peak ceiling). This evens out perceived volume without modifying the MP3s, compressing their dynamics, or changing the system volume. If there is no audio device, the game can still run silently.

After adding or replacing soundtrack MP3s, regenerate the shipped measurements with `python3 soundtrack/measure_loudness.py` (requires FFmpeg only for this step).

## Play

| Input | Browse | Confirm / Join | Back | Start |
| --- | --- | --- | --- | --- |
| Keyboard layout 1 | WASD | Space | Q | E |
| Keyboard layout 2 | Arrow keys | Enter | Backspace | Right Shift |
| Controller | D-pad / left stick | South button (A on Xbox) | East button (B on Xbox) | Start |

Each player joins with their own input. Choose Purple or Green, then lock a character. Duplicate picks are allowed. Once both teams are full and locked, press **Start** separately to kick off. A 2v2 match needs at least two controllers if both keyboard layouts are used.

In a match, move with A / D, Left / Right, or the controller D-pad / left stick. Jump with W, Up, or the controller south button. Double-tap S, Down, or controller down in midair to dive. Double-tap either horizontal direction to dash on the ground or in midair. Dash sideways into a resting ball to pop it straight up by about one and a half character heights. Escape or your Start binding toggles pause. If a controller is removed, use Confirm on an unassigned input to fill the named seat, then Start to resume. After three goals, Confirm plays a rematch with the same lineup; Back returns to the lobby.

See the [design](docs/superpowers/specs/2026-11-27-speedball-design.md) and [implementation plan](docs/superpowers/plans/2026-11-27-speedball.md).

## Heating Up

Score two goals in a row with the same player to light that player's flame. Tap `F` (WASD layout), `/` or keypad `0` (arrow layout), or the controller's west face button to spend the charge and ignite. Catch the ball within **5 seconds**, then tap again within **10 seconds** to fire along the sweeping arrow on release. Each player can activate this once per match.
