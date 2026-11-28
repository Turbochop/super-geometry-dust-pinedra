"""Build the private 96 ms MrAudio runtime from the verified Pinedra SDL2."""

import argparse
import hashlib
import struct
from pathlib import Path


ORIGINAL_SHA256 = "7941be62ad0c4a97a00da896403b21e5bf34aae41bd4895d933bc9079ea78275"
# Thumb-2 instructions in MRAUDIO_OpenDevice, in little-endian halfword order.
PATCHES = (
    (0x9E6CA, "02 eb 42 02", "02 eb c2 02", "3 to 9 device periods"),
    (0x9E714, "4f f4 c0 61", "41 f2 00 21", "1536 to 4608 queued frames in log"),
)


def file_offset(data: bytes, address: int, length: int) -> int:
    if data[:6] != b"\x7fELF\x01\x01" or struct.unpack_from("<HH", data, 16) != (3, 40):
        raise ValueError("expected a little-endian ELF32 ARM shared object")
    headers = struct.unpack_from("<I", data, 28)[0]
    entry_size, entry_count = struct.unpack_from("<HH", data, 42)
    for index in range(entry_count):
        entry = headers + index * entry_size
        kind, offset, loaded_at, _, file_size = struct.unpack_from("<IIIII", data, entry)
        if kind == 1 and loaded_at <= address and address + length <= loaded_at + file_size:
            return offset + address - loaded_at
    raise ValueError(f"0x{address:x} is outside the file-backed load segments")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="unmodified Pinedra libSDL2-2.0.so.0")
    parser.add_argument("destination", type=Path, help="private SDL2 library destination")
    args = parser.parse_args()
    if args.source.resolve() == args.destination.resolve():
        parser.error("the output must be separate from the installed library")

    original = args.source.read_bytes()
    digest = hashlib.sha256(original).hexdigest()
    if digest != ORIGINAL_SHA256:
        parser.error(f"unexpected input SHA-256 {digest}")

    patched = bytearray(original)
    print(f"source SHA-256 {digest}")
    for address, before_hex, after_hex, description in PATCHES:
        before = bytes.fromhex(before_hex)
        after = bytes.fromhex(after_hex)
        offset = file_offset(original, address, len(before))
        if original[offset : offset + len(before)] != before:
            raise ValueError(f"unexpected instruction bytes at 0x{address:x}")
        patched[offset : offset + len(before)] = after
        print(f"VA 0x{address:x}, file 0x{offset:x}: {before_hex} -> {after_hex} ({description})")

    if args.destination.exists():
        if args.destination.read_bytes() != patched:
            parser.error("destination already exists with different contents")
    else:
        args.destination.write_bytes(patched)
    print(f"private SHA-256 {hashlib.sha256(patched).hexdigest()}  {args.destination}")


if __name__ == "__main__":
    main()
