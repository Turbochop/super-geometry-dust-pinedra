"""Extract game data from the verified OpenPandora Super Geometry Dust PND."""

import argparse
import hashlib
import sys
from pathlib import Path


PND_SHA256 = "080a37b469478e9757be15b63e2a44028d8a3bcad2ffde01a2e0a0446f379601"
ASSET_TYPES = {".ogg", ".mp3", ".wav", ".png"}


def extract(pnd, destination):
    sys.path.insert(0, str(Path(__file__).resolve().parent / "vendor"))
    from PySquashfsImage import SquashFsImage

    with pnd.open("rb") as source:
        digest = hashlib.sha256()
        for block in iter(lambda: source.read(1 << 20), b""):
            digest.update(block)
        if digest.hexdigest() != PND_SHA256:
            raise ValueError("expected the original OpenPandora v2.0.0.0 PND")

        destination.mkdir(parents=True, exist_ok=True)
        with SquashFsImage(source, closefd=False) as image:
            for entry in image.root:
                name = Path(entry.name)
                if entry.is_file and (name.name == "SuperGeometryDust" or name.suffix in ASSET_TYPES):
                    with (destination / name.name).open("xb") as target:
                        for block in entry.iter_bytes():
                            target.write(block)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pnd", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    try:
        extract(args.pnd, args.destination)
    except (OSError, ValueError) as error:
        parser.exit(1, f"PND extraction failed: {error}\n")
