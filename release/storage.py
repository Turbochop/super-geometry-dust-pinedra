"""Locate the game for setup and remove only files installed by this port."""

import hashlib
import os
import shutil
import signal
import sys
import tempfile
from pathlib import Path

TITLE = "super-geometry-dust"
PROGRAM = "SuperGeometryDust-pinedra"
BUILDS = {
    "05c2baa04a8af17d0acf33ff23793baccb9b8fe6be23429bcafadee91e8f890b",  # 20261128
    "80c4179ae7b27b8e3818751f1868a4119c07b9fe3ac8e7890fd37798c068f452",
}
# Both releases use the same v2.0 PND. Do not glob the player's own files.
FILES = """
run.sh .pinedra-version
lib/libsgd-pinedra.so lib/libpng12.so.0 lib/libpng12-LICENSE.txt
lib/libSDL2-2.0.so.0 lib/SDL2-LICENSE.txt
asteroidBreak.wav asteroidBreak_slow.wav asteroidBreak_soft.wav asteroidBreak_soft_slow.wav
asteroidImpact.wav asteroidImpact_slow.wav asteroidIncoming.wav
bomb1.wav bomb1_slow.wav bombParticle.png bomb_enemy.wav bomb_enemy_slow.wav
extraBomb.wav extraBombVoice.wav extraLife.wav extraLifeVoice.wav font.png gameOverVoice.wav
George_Ellinas_-_Pulse_(George_Ellinas_remix).mp3 George_Ellinas_-_Pulse_(George_Ellinas_remix).mp3.wav
laser1.wav laser2.wav laser3.wav laser4.wav laser4_soft.wav laser4_soft_slow.wav
laserUpVoice.wav laser_pellet.wav laser_pellet_slow.wav menuChange.wav menuLoop.ogg menuSelect.wav
morgantj_pROgraM_vs_Us3R.mp3 morgantj_pROgraM_vs_Us3R.mp3.wav musicLoop.ogg
particle_pellet.png particle_round.png playerDeath.wav repair.wav rez.wav
Sawtooth_Carcinogens.mp3 Sawtooth_Carcinogens.mp3.wav screen1.png screen2.png screen3.png sgd.png
snake.wav snake_slow.wav splosion.wav splosion1.wav splosion_soft.wav splosion_soft_slow.wav
superLaserUp.wav superLaserVoice.wav super_geometry_dust.png timeWarp.wav timeWarpBack.wav
vortex.wav warnerGameIntro.ogg warnerGameMainLoop.ogg
""".split()
MENU = {
    "pinedra/cores.d/super-geometry-dust.txt": "6c6112013e6a953486be00e7ddc60208e10da6b2cbeda6807da55a9c3449be94",
    "_Other/Super Geometry Dust (Pinedra).mgl": "5b0271a0b1c6bd25b58153c9dcdd1256c3c8edab2fb3df263b75b35bf6692a9e",
}


def game_path(fat):
    # Collection supplies its resolved folder. On a manual reinstall find a
    # moved game even if MiSTer numbered the USB drives differently at boot.
    data = Path("games/pinedra") / TITLE
    default = fat / data
    target = os.environ.get("SGD_DATA")
    drives = []
    if fat == Path("/media/fat"):
        mounts = {line.split()[1] for line in Path("/proc/mounts").read_text().splitlines()}
        drives = [p for p in [*(Path("/media/usb%d" % i) for i in range(8)), fat / "cifs"]
                  if str(p) in mounts]
    elif target:
        # Isolated installer tests use simulated stores below their fake card.
        drives = [fat / "usb0", fat / "cifs"]
    if not target:
        cfg = fat / "pinedra/settings/paths.cfg"
        if cfg.is_file():
            for line in cfg.read_text().splitlines():
                if line.startswith("data." + TITLE + "="):
                    target = line.split("=", 1)[1]
        if target or not (default / PROGRAM).exists():
            for drive in drives:
                if (drive / data / PROGRAM).is_file():
                    target = drive / data
                    break
    game = Path(target) if target else default
    if game not in [default] + [drive / data for drive in drives] or game.resolve() != game:
        raise ValueError(f"Check the game drive and reconnect it if necessary. Cannot use {game}")
    return game


def check_closed(game):
    for proc in Path("/proc").glob("[0-9]*"):
        try:
            exe = Path(os.readlink(proc / "exe"))
            if exe.name == PROGRAM and (exe == game / PROGRAM or (proc / "cwd").resolve() == game):
                raise ValueError("Quit Super Geometry Dust first.")
        except OSError:
            continue


def uninstall(fat, game):
    for directory in (game / "lib", fat / "pinedra/cores.d", fat / "_Other"):
        if directory.resolve() != directory:
            raise ValueError(f"Unexpected link at {directory}")
    exe = game / PROGRAM
    if not exe.exists():
        print("Super Geometry Dust is already absent.")
        return
    if exe.is_symlink() or hashlib.sha256(exe.read_bytes()).hexdigest() not in BUILDS:
        raise ValueError(f"Unrecognized game executable. Nothing removed from {game}")
    check_closed(game)
    paths = [game / name for name in FILES] + [exe]
    for p in paths:
        if p.is_symlink() or (p.exists() and not p.is_file()):
            raise ValueError(f"Unexpected file at {p}")
    entries = []
    for name, digest in MENU.items():
        path = fat / name
        if path.is_file() and not path.is_symlink() and hashlib.sha256(path.read_bytes()).hexdigest() == digest:
            entries.append(path)
        elif path.exists():
            print(f"Keeping modified menu entry {path}")
    # Rename on each file's own drive. Restore on failure before discarding
    # the staged files. The launcher and executable are never run here.
    stage = Path(tempfile.mkdtemp(prefix=".sgd-uninstall.", dir=game.parent))
    moved = []
    try:
        for p in entries + paths:
            if not p.exists():
                continue
            if p in entries:
                dst = p.with_name("." + p.name + stage.name)
            else:
                dst = stage / p.relative_to(game)
                dst.parent.mkdir(exist_ok=True)
            if dst.exists() or dst.is_symlink():
                raise ValueError(f"Unexpected staging file at {dst}")
            p.rename(dst)
            moved.append((p, dst))
    except BaseException:
        for p, dst in reversed(moved):
            dst.rename(p)
        shutil.rmtree(stage)
        raise
    for _, dst in moved:
        dst.unlink()
    for directory in (stage / "lib", stage, game / "lib", game):
        if directory.is_dir() and not any(directory.iterdir()):
            directory.rmdir()
    print("Uninstalled Super Geometry Dust.")
    if game.exists():
        print(f"Kept scores, settings and other personal files in {game}")


def main():
    fat = Path(os.environ.get("SGD_FAT") or "/media/fat").resolve(strict=True)
    game = game_path(fat)
    if sys.argv[1:] == ["--path"]:
        print(game)
        return
    if sys.argv[1:] != ["--uninstall"]:
        raise ValueError("Use the install or uninstall script in Scripts.")
    if not game.parent.is_dir():
        print("Super Geometry Dust is already absent.")
        return
    lock = game.parent / ".sgd-install.lock"
    try:
        lock.mkdir()
    except FileExistsError:
        raise ValueError("Setup or uninstall is already running.")
    try:
        uninstall(fat, game)
    finally:
        lock.rmdir()


if __name__ == "__main__":
    signal.signal(signal.SIGTERM, signal.default_int_handler)
    try:
        main()
    except (ValueError, OSError, RuntimeError) as error:
        sys.exit(f"Super Geometry Dust: {error}")
