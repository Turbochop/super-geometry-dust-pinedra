# Super Geometry Dust for MiSTer Pinedra

## Install

1. Install Pinedra GPU first. This port was tested with Pinedra release **20261127** (core 1.4.1, driver 0.5.59). Allow at least **150 MB** of free space on the MiSTer SD card for a first install.
2. Extract this ZIP to the root of your MiSTer SD card, merging the `Scripts` folder. Keep `install_super_geometry_dust.sh` and its `sgd-pinedra` data folder together under `Scripts`.
3. In MiSTer, open **Scripts → install_super_geometry_dust** and wait for the installer to finish. It extracts the game from the bundled PND, patches the executable, and prepares its music on the MiSTer. This works offline.
4. Launch **Other → Super Geometry Dust (Pinedra)**.

The installer preserves your high scores and settings on reinstall. It keeps the previous installation in `games/pinedra/backups`. On Pinedra release 20261127 its SDL2 build gets a private audio buffer patch. Later Pinedra releases set the larger buffer themselves (`PND_AUDIO_MS` in `run.sh`), and the installer reports which of the two applies.

## Move or uninstall

Quit the game first. Run **Scripts → uninstall_super_geometry_dust** to remove the game and its original shortcuts. The prompt starts on **No**. This keeps your scores, game settings, controller mappings, backups and other personal files. Reinstall on the same drive to use your scores again. The script also works with the November 2026 release.

If your version of Pinedra Collection offers **Move** and **Delete** in this game's Settings, Move takes the entire game folder to another drive. **Delete erases the whole game folder, including high scores and in-game settings.** Use the script above to keep them.

The installer stays in `Scripts` for reuse. To remove the setup files too, remove only `install_super_geometry_dust.sh`, `uninstall_super_geometry_dust.sh` and the `sgd-pinedra` folder from `Scripts`.

## Controls

Use the left stick to move and the right stick to aim and fire by default. Use the D-pad to navigate menus and Start to pause. Menus and dialogs follow Pinedra Collection's **A** for OK and **B** for Back, including when paused.

To fire with the face buttons, center the right stick or select face buttons for firing in Options. **Y** fires up, **B** right, **A** down and **X** left. Hold two adjacent buttons to fire diagonally. The same directions apply if you assign the face buttons to movement. On an SNES-style controller, use the game's MiSTer mapping to assign the buttons by position.

Prompts use Xbox letters for Pinedra's mapped buttons. At name entry, the gold triangle marks the current letter. Use D-pad Up or Down to change it, Right to add it, and Left to erase. Press **A** to save or **B** to discard the entry after confirmation.

On High Scores, switch categories with **LB/RB**. **X** restores the displayed category's starter scores and **Y** restores all four categories. Every confirmation starts on **No**. Move Left or Up to select Yes and press **A** to confirm. **B** goes back without making changes.

## Credits and sources

- **Original game by wermy.** The unmodified OpenPandora v2.0.0.0 PND is included as published. The repository marks it “Redistribute: Allowed.” Original music and icon credits are in the game. [Official OpenPandora release](https://repo.openpandora.org/?app=SuperGeometryDust-23703&page=detail)
- **MiSTerFPGA/PinedraGPU port by Turbochop via Codex.** The supplied patch scripts generate the modified executable and private audio library during installation.
- **PySquashfsImage 0.9.0** is included as unmodified Python source, with its upstream license texts and original source archive in `Scripts/sgd-pinedra/vendor`. [PySquashfsImage source](https://github.com/matteomattei/PySquashfsImage/tree/v0.9.0)
- **libpng 1.2.59** is included with its license in `Scripts/sgd-pinedra/lib`. [libpng source](https://github.com/pnggroup/libpng/releases/tag/v1.2.59)

Original PND SHA-256 `080a37b469478e9757be15b63e2a44028d8a3bcad2ffde01a2e0a0446f379601`
