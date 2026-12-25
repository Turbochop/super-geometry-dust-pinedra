"""Build a MiSTer trial from the original Super Geometry Dust v2.0 PND."""

import argparse
import hashlib
import shutil
import subprocess
import tempfile
from pathlib import Path

from patch_game import SHIM, patch


HERE = Path(__file__).resolve().parent
PND_SHA256 = "080a37b469478e9757be15b63e2a44028d8a3bcad2ffde01a2e0a0446f379601"
ORIGINAL = "SuperGeometryDust"
EXECUTABLE = "SuperGeometryDust-pinedra"
STAGE = HERE / "build" / "install"


def build(args):
    pnd = args.pnd.resolve()
    if hashlib.sha256(pnd.read_bytes()).hexdigest() != PND_SHA256:
        raise ValueError("expected the original v2.0.0.0 PND used for this port")
    (STAGE / "lib").mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="sgd-pnd-") as tmp:
        extracted = Path(tmp)
        subprocess.run([args.seven_zip, "x", "-tsquashfs", "-bso0", "-bsp0",
                        f"-o{extracted}", "-x!.svn", str(pnd)], check=True)
        (STAGE / EXECUTABLE).write_bytes(patch((extracted / ORIGINAL).read_bytes()))
        for asset in extracted.iterdir():
            if asset.suffix.lower() in {".ogg", ".mp3", ".wav", ".png"}:
                shutil.copyfile(asset, STAGE / asset.name)
            if asset.suffix.lower() == ".mp3":
                # Pinedra's SDL 1.2 mixer can stream PCM music but has no MP3 decoder.
                subprocess.run([
                    args.ffmpeg, "-nostdin", "-hide_banner", "-loglevel", "error", "-y",
                    "-i", str(asset), "-map", "0:a:0", "-map_metadata", "-1",
                    "-c:a", "pcm_s16le", str(STAGE / (asset.name + ".wav")),
                ], check=True)

    driver = args.pinedra_lib.resolve()
    lib = STAGE / "lib"
    subprocess.run([
        args.cc, "-mcpu=cortex-a9", "-mfpu=neon", "-mfloat-abi=hard", "-marm",
        "-std=gnu11", "-O2", "-g", "-fPIC", "-Wall", "-Wextra", "-Werror",
        "-shared", f"-Wl,-soname,{SHIM}", "-Wl,-z,defs", "-Wl,--allow-shlib-undefined",
        "-I", str(args.sdl_include.resolve()),
        str(HERE / "abi.c"), str(HERE / "graphics.c"), str(HERE / "platform.c"), str(HERE / "scores.c"),
        str(driver / "libGL.so.1"), str(driver / "libSDL-1.2.so.0"),
        str(driver / "libSDL_mixer-1.2.so.0"),
        "-lm", "-ldl", "-o", str(lib / SHIM),
    ], check=True)
    for name in ("libpng12.so.0", "libpng12-LICENSE.txt"):
        shutil.copyfile(HERE / "third-party" / name, lib / name)
    shutil.copyfile(HERE / "run.sh", STAGE / "run.sh")
    print(f"Staged {STAGE}")
    for file in (STAGE / EXECUTABLE, lib / SHIM, lib / "libpng12.so.0"):
        print(f"{hashlib.sha256(file.read_bytes()).hexdigest()}  {file.name}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pnd", type=Path)
    parser.add_argument("--cc", required=True)
    parser.add_argument("--sdl-include", required=True, type=Path)
    parser.add_argument("--pinedra-lib", required=True, type=Path)
    parser.add_argument("--seven-zip", required=True)
    parser.add_argument("--ffmpeg", required=True)
    build(parser.parse_args())
