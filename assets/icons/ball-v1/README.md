# Speedball game icon

Black ball, white pixel rim and electric-purple seams, derived from the title-screen ball.

- `speedball.png`: 1024 × 1024 main icon, transparent outside the ball.
- `speedball.ico`: Windows icon containing 16, 24, 32, 48, 64, 128 and 256 px images.
- `speedball.icns`: macOS bundle icon with standard 1× and 2× representations.
- `png/`: individual 16–1024 px PNGs for window icons and Linux desktop packaging.
- `variants/`: full SPEED lettering and simplified S glyph masters.
- `source/`: original generated artwork; use exported icons for the game.

The S glyph is used for small window/title-bar sizes; larger icons carry SPEED.
Exported art uses a fixed pixel grid, three colors, and binary transparency.

## Integration

Set the native window icon using the platform/window-library API and the PNG sizes it accepts. Include the ICO in Windows executable resources for Explorer/taskbar branding. Package the ICNS in the macOS app bundle Resources directory and reference it from the bundle icon setting. Install PNGs with the Linux desktop entry's icon name. A window icon and executable/bundle icon are separate settings; configure both where supported.

The game sets its runtime icon through SDL. The build also uses the ICNS for `Speedball.app`, embeds the ICO on Windows, and installs a Linux desktop entry with the PNG sizes.
