# Super Geometry Dust for MiSTer Pinedra

A port of wermy’s OpenPandora twin-stick shooter. The MiSTer version runs on Pinedra GPU with a 640×480 viewport, controller-friendly menus and high-score entry, and an offline installer.

![Arcade Mode running on MiSTer Pinedra at 640×480](docs/arcade.png)

## Install

1. Install Pinedra GPU release **20261127** or newer and allow at least **150 MB** of free space on your MiSTer SD card. This port was tested on release 20261127, core 1.4.1 and driver 0.5.59. [Pinedra installation instructions](https://www.patreon.com/pinedragpu/posts/introducing-gpu-174494389)
2. Download the **offline installer ZIP** from [Releases](https://github.com/Turbochop/super-geometry-dust-pinedra/releases/latest). It includes the original OpenPandora v2.0.0.0 PND.
3. Extract the ZIP to the **root** of the MiSTer SD card. Merge the `Scripts` folder and keep `install_super_geometry_dust.sh` beside the `sgd-pinedra` data folder inside it.
4. On MiSTer, run **Scripts → install_super_geometry_dust**. The installer extracts the game, patches the executable, and converts its three MP3 tracks on the MiSTer.
5. Open **Other → Super Geometry Dust (Pinedra)**.

Settings and high scores are stored in `games/pinedra/super-geometry-dust`. To update, quit the game, extract the new ZIP, and rerun the script. The installer preserves the settings and all four score tables and keeps the previous install in `games/pinedra/backups`.

On Pinedra release 20261127 the installer makes a private copy of its SDL2 build with a larger audio buffer. Later Pinedra releases set that buffer themselves (`PND_AUDIO_MS` in `run.sh`), and the game then uses Pinedra's own SDL2, also when Pinedra is updated after the game was installed.

## Controls

| Action | Controller | Keyboard |
| --- | --- | --- |
| Move | Left stick | WASD |
| Aim and fire | Right stick | IJKL |
| Navigate menus | D-pad | Arrow keys |
| Confirm | Bottom face button | Enter |
| Go back | Right face button | Backspace |
| Pause | Start | Escape |
| Left and right shoulder actions | L and R shoulder buttons | Q and E |

Options can assign movement or firing to the D-pad, either stick, or the face buttons. When assigned to gameplay, the face buttons act as directions by position, with the top button as up.

When you earn a high score, use Up and Down to change the highlighted character in place. Right adds it and Left erases the last character. Use the bottom face button to save or the right face button to cancel. You can enter up to 13 characters.

## Game modes

| Mode | Goal | Left shoulder (Q) | Right shoulder (E) |
| --- | --- | --- | --- |
| **Arcade** | Shoot enemies, pick up upgrades, and build your score. | Decoy Bomb | Bomb |
| **Meteor Shower** | Protect three structures from asteroids. Use the repair laser to repair damage to the structures. | Vortex when charged | Toggle between the regular and repair lasers |
| **Survival** | Last as long as you can on one life with a limited supply of bombs. | Decoy Bomb | Bomb |
| **Scavenger** | Refill your ammo with drops from defeated enemies. Time Warp helps you reach the drops. | Time Warp when charged | Bomb, if available |

The left shoulder deploys a decoy in modes that offer it. The decoy attracts enemies and then explodes. Shoot the clustered enemies before it detonates if you want the points. [wermy’s decoy explanation](https://www.pyra-handheld.com/boards/threads/super-geometry-dust.62106/page-8#post-1026806) · [Scoring tips](https://www.pyra-handheld.com/boards/threads/super-geometry-dust.62106/page-9#post-1026836)

The mode descriptions are adapted from wermy’s Pandora release thread. [Original release post](https://www.pyra-handheld.com/boards/threads/super-geometry-dust.62106/#post-1026663) · [Meteor Shower and Survival](https://www.pyra-handheld.com/boards/threads/super-geometry-dust.62106/page-11#post-1026876) · [Version 2.0 update](https://pyra-handheld.com/boards/threads/super-geometry-dust.62106/page-15#post-1026948)

## Credits

- **Original game by wermy.** The offline release includes the unmodified PND, which the Pandora repository marks “Redistribute: Allowed.” Original music and icon credits are in the game. [OpenPandora package listing](https://www.repo.openpandora.org/?app=SuperGeometryDust-23703&page=detail)
- **MiSTerFPGA/PinedraGPU port by Turbochop via Codex.**

See [Build and testing](docs/BUILD.md) to build the shim or reproduce the offline ZIP.
