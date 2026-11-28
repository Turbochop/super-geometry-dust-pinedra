# Super Geometry Dust for MiSTer Pinedra

## Install

1. Install Pinedra GPU first. This port was tested with Pinedra release **20261127** (core 1.4.1, driver 0.5.59). Allow at least **150 MB** of free space on the MiSTer SD card for a first install.
2. Extract this ZIP to the root of your MiSTer SD card, merging the `Scripts` folder. Keep `install_super_geometry_dust.sh` and its `sgd-pinedra` data folder together under `Scripts`.
3. In MiSTer, open **Scripts → install_super_geometry_dust** and wait for the installer to finish. It extracts the game from the bundled PND, patches the executable, and prepares its music on the MiSTer. This works offline.
4. Launch **Other → Super Geometry Dust (Pinedra)**.

The installer preserves your high scores and settings on reinstall. It keeps the previous installation in `games/pinedra/backups`. On Pinedra release 20261127 its SDL2 build gets a private audio buffer patch. Later Pinedra releases set the larger buffer themselves (`PND_AUDIO_MS` in `run.sh`), and the installer reports which of the two applies.

## Controls

Use the left stick to move and the right stick to aim and fire by default. Use the D-pad to navigate menus, the bottom face button to confirm, the right face button to go back, and Start to pause. Options can assign movement or firing to the four face buttons by position.

For high-score names, use D-pad Up or Down to change the highlighted character, Right to add it, and Left to erase the last character. Confirm with the bottom face button.

## Credits and sources

- **Original game by wermy.** The unmodified OpenPandora v2.0.0.0 PND is included as published. The repository marks it “Redistribute: Allowed.” Original music and icon credits are in the game. [Official OpenPandora release](https://repo.openpandora.org/?app=SuperGeometryDust-23703&page=detail)
- **MiSTerFPGA/PinedraGPU port by Turbochop via Codex.** The supplied patch scripts generate the modified executable and private audio library during installation.
- **PySquashfsImage 0.9.0** is included as unmodified Python source, with its upstream license texts and original source archive in `Scripts/sgd-pinedra/vendor`. [PySquashfsImage source](https://github.com/matteomattei/PySquashfsImage/tree/v0.9.0)
- **libpng 1.2.59** is included with its license in `Scripts/sgd-pinedra/lib`. [libpng source](https://github.com/pnggroup/libpng/releases/tag/v1.2.59)

Original PND SHA-256 `080a37b469478e9757be15b63e2a44028d8a3bcad2ffde01a2e0a0446f379601`
