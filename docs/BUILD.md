# Build and testing

## Build the port

Use the original Super Geometry Dust v2.0.0.0 PND from the [OpenPandora package listing](https://www.repo.openpandora.org/?app=SuperGeometryDust-23703&page=detail). You will also need Python 3.9 or newer, ARM Linux hard-float GCC, SDL2 headers, the installed Pinedra library directory, 7-Zip with SquashFS support, and FFmpeg.

```sh
python build.py GAME.pnd --cc GCC --sdl-include INCLUDE --pinedra-lib LIB --seven-zip 7Z --ffmpeg FFMPEG
```

Use the directory containing `SDL2/SDL.h` for `INCLUDE`. This builds the staged game and shim under `build/install`. To reproduce the private audio library on the tested 20261127 release, run the following command and copy the SDL2 license from the Pinedra package alongside the result.

```sh
python patch_pinedra_audio.py LIB/libSDL2-2.0.so.0 build/install/lib/libSDL2-2.0.so.0
```

## Package the offline installer

Download the [PySquashfsImage 0.9.0 source distribution](https://pypi.org/project/PySquashfsImage/0.9.0/#files), then run the packaging script. It uses the shim under `build/install/lib` by default.

```sh
python release/build_zip.py GAME.pnd PySquashfsImage-0.9.0.tar.gz build/Super-Geometry-Dust-Pinedra.zip
```

The release installer extracts the original PND with the bundled PySquashfsImage source and uses the installed Pinedra SDL2 mixer to decode MP3s to PCM WAV. The ZIP also includes the ARM hard-float libpng 1.2.59 binary and its license. [PySquashfsImage source](https://github.com/matteomattei/PySquashfsImage/tree/v0.9.0) · [libpng source](https://github.com/pnggroup/libpng/releases/tag/v1.2.59)

## Compatibility shim

The patch changes the ELF loader and imports on a copy of the OpenPandora executable. The shim bridges the ARM floating-point calling conventions, maps Pandora input to MiSTer controllers, and uses Pinedra SDL2 for the window and OpenGL context. It replaces the original point sprites with textured quads and preserves the RGB565 destination-alpha behavior used for particle blending: on Pinedra driver 0.5.61 and later the driver gives the window no alpha (`PND_ALPHA_BITS=0` in `run.sh`), on older drivers the shim maps `GL_DST_ALPHA` to `GL_ONE`. The quads stay even though Pinedra driver 0.5.62 draws point sprites itself: the shim culls the off-screen stars on the game's thread, and with the driver's sprites that work moves to the driver's thread, which is this game's limit on the MiSTer (50 instead of 60 frames a second at 800 MHz). It also lets the game load assets during the Pinedra splash before it presents the title screen and starts the music. [OpenGL ES 1.1 blending specification](https://registry.khronos.org/OpenGL/specs/es/1.1/es_full_spec_1.1.pdf#page=118)

## Score menu regression test

`tests/score_probe.c` exercises the installed ARM code with disposable scores. It intercepts display startup and mixer calls. It checks the four modes at every rank, subsequent saves, name limits, confirmation defaults, held buttons, reset scope, displayed names and menu music calls. It does not open a window or play sound.

Build the probe with the same ARM compiler and copy the resulting `score_probe.so` to a test folder on the MiSTer.

```sh
GCC -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -marm -O2 -fPIC -shared tests/score_probe.c -o score_probe.so
```

From that folder, run the following commands on the MiSTer. The game initializes its score files before the probe starts, so the working directory must be empty.

```sh
(
    set -eu
    game=/media/fat/games/pinedra/super-geometry-dust
    testdir=$(mktemp -d /tmp/sgd-scores-XXXXXXXX)
    cp score_probe.so "$game/SuperGeometryDust-pinedra" "$testdir/"
    cd "$testdir"
    LD_LIBRARY_PATH="$game/lib:/media/fat/pinedra/lib" LD_BIND_NOW=1 \
        LD_PRELOAD="$testdir/score_probe.so" ./SuperGeometryDust-pinedra
    echo "Test tables are in $testdir"
)
```

## Face-button regression test

`tests/firing_probe.c` supplies simulated SDL inputs to the game and records the coordinates passed to `Game::fireLaser` in the test process. It checks four directions, four diagonals, release, right-stick priority and movement with the face buttons. It runs before display startup. Use the same ARM compiler and SDL2 headers as the shim, with assertions enabled.

```sh
GCC -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -marm -O2 -fPIC -shared -I"$SDK/include" tests/firing_probe.c -o firing_probe.so -ldl
```

Copy the probe to a test folder on the MiSTer. From there, run each controller path with a fresh working directory so the game cannot write to your score tables.

```sh
(
    set -eu
    game=/media/fat/games/pinedra/super-geometry-dust
    probe="$PWD/firing_probe.so"
    for pad in direct virtual; do
        testdir=$(mktemp -d /tmp/sgd-scores-XXXXXXXX)
        cp "$probe" "$game/SuperGeometryDust-pinedra" "$testdir/"
        cd "$testdir"
        unset VIRTUAL_PAD
        if [ "$pad" = virtual ]; then export VIRTUAL_PAD=1; fi
        LD_LIBRARY_PATH="$game/lib:/media/fat/pinedra/lib" LD_BIND_NOW=1 \
            LD_PRELOAD="$testdir/firing_probe.so" ./SuperGeometryDust-pinedra
        echo "Test files are in $testdir"
    done
)
```

## Smoke test on MiSTer

Put a single mode number and a newline in `smoke.request` in the installed game folder, then open the usual shortcut. Use `0` for Arcade, `1` for Meteor Shower, `2` for Survival, or `3` for Scavenger. The runner consumes the request, records menu and gameplay frames in `smoke-N.log`, captures frames, and exits to the MiSTer menu.

The offline release was tested with Pinedra release 20261127, core 1.4.1, and driver 0.5.59. A clean install and reinstall were verified on MiSTer. During reinstall, the settings file and all four score tables matched their preinstall checksums.
