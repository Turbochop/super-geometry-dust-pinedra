"""Build the offline MiSTer release from the official PND and tested shim."""

import argparse
import hashlib
import tarfile
import zipfile
from pathlib import Path

from extract_pnd import PND_SHA256


RELEASE = Path(__file__).resolve().parent
PORT = RELEASE.parent
DATA = "Scripts/sgd-pinedra"
EXTRACTOR_SOURCE = "PySquashfsImage-0.9.0"
EXTRACTOR_SHA256 = "d3330ccd111ac2ef2cebf0c392077fe8608e2760862531d960ec9cb6c6d3655f"


def standalone_uninstaller():
    # The same confirmation prompt and removal code, also downloadable
    # without the PND for people who used Collection's temporary setup.
    script = (RELEASE / "uninstall_super_geometry_dust.sh").read_text(encoding="utf-8")
    prompt, sep, _ = script.partition("exec python3 -B ")
    if not sep:
        raise ValueError("missing uninstaller entry point")
    code = (RELEASE / "storage.py").read_text(encoding="utf-8")
    return (prompt + "exec python3 -B - --uninstall <<'SGD_PYTHON'\n" +
            code.rstrip() + "\nSGD_PYTHON\n").encode("utf-8")


def build(pnd, extractor_source, shim, output):
    if hashlib.sha256(pnd.read_bytes()).hexdigest() != PND_SHA256:
        raise ValueError("expected the original OpenPandora v2.0.0.0 PND")
    if hashlib.sha256(extractor_source.read_bytes()).hexdigest() != EXTRACTOR_SHA256:
        raise ValueError("expected the official PySquashfsImage 0.9.0 source distribution")

    output.parent.mkdir(parents=True, exist_ok=True)
    temporary = output.with_suffix(".zip.tmp")
    try:
        with zipfile.ZipFile(temporary, "w", compression=zipfile.ZIP_DEFLATED) as package:
            package.write(RELEASE / "README.md", "Super Geometry Dust - Install.md")
            script = "install_super_geometry_dust.sh"
            package.write(RELEASE / script, "Scripts/" + script)
            package.writestr("Scripts/uninstall_super_geometry_dust.sh", standalone_uninstaller())
            package.write(pnd, f"{DATA}/supergeometrydust.pnd", compress_type=zipfile.ZIP_STORED)
            for name in ("extract_pnd.py", "convert_music.py", "storage.py"):
                package.write(RELEASE / name, f"{DATA}/{name}")
            for name in ("patch_game.py", "patch_pinedra_audio.py", "run.sh",
                         "super-geometry-dust.txt", "Super Geometry Dust (Pinedra).mgl"):
                package.write(PORT / name, f"{DATA}/{name}")
            package.write(shim, f"{DATA}/lib/libsgd-pinedra.so")
            for name in ("libpng12.so.0", "libpng12-LICENSE.txt"):
                package.write(PORT / "third-party" / name, f"{DATA}/lib/{name}")
            package.write(extractor_source, f"{DATA}/vendor/{EXTRACTOR_SOURCE}.tar.gz")
            with tarfile.open(extractor_source, "r:gz") as upstream:
                for entry in upstream.getmembers():
                    name = entry.name.removeprefix(EXTRACTOR_SOURCE + "/")
                    if entry.isfile() and (name.startswith("PySquashfsImage/")
                                            or name in {"LICENSE.GPL3", "LICENSE.LGPL"}):
                        with upstream.extractfile(entry) as source:
                            package.writestr(f"{DATA}/vendor/{name}", source.read())
        temporary.replace(output)
    finally:
        temporary.unlink(missing_ok=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pnd", type=Path)
    parser.add_argument("extractor_source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--shim", type=Path, default=PORT / "build/install/lib/libsgd-pinedra.so")
    args = parser.parse_args()
    build(args.pnd, args.extractor_source, args.shim, args.output)
