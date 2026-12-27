# Visual assets and where they came from

## The app icon

`field-station-icon.svg` is the icon's drawing: a mast on a summit, sending, under a daytime sky. It was made for Field Station in December 2026 and contains no Lab599 artwork or branding. `field-station-icon.png` is that drawing at 1024 pixels.

`sh build-icon.sh` turns the 1024-pixel image into `AppIcon.icns` (here and in `../Resources/`) and the `AppIcon.png` preview, using macOS `sips` and `iconutil`. The `.icns` files committed with the drawing were made with another tool and hold the same picture; running the script on a Mac replaces them with a full set of sizes.

## Lab599 images

The repository still contains a Lab599 logo and photographs of the radios: `tx500_radio.png` here, and `lab599_logo.png` and the `tx500_*.png` files under `../Resources/`. The app shows the photographs on the firmware screen, where they help an operator confirm which model is being updated, and they must stay accurate for each radio. The logo is drawn on the Radio Screen mirror.

These came with the original project, Lab599 Utility. Its owner recorded, on 5 November 2026, that he had received the required written permission for them. That permission was given to the original project. Their presence here does not establish permission for Field Station to redistribute them and does not imply that Lab599 endorses it.

The original project's own icons (the "Obsidian Signal" icon and the earlier firmware-updater icon) are no longer carried here; they are in [the original repository](https://github.com/fact0real/Lab599-Utility/tree/main/assets).
