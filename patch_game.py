"""Retarget the original v2.0 Pandora executable to the MiSTer shim."""

import argparse
import hashlib
import struct
from pathlib import Path


ORIGINAL_SHA256 = "f2017b99e1634b867340b9c1547aeb9e71c0c22946e87d63bd4f69af55a4bd15"
SHIM = "libsgd-pinedra.so"
INTERPRETER = b"/lib/ld-linux-armhf.so.3\0"
REMOVE_LIBRARIES = {
    "libGLES_CM.so", "libEGL.so", "libIMGegl.so", "libsrv_um.so",
    "libX11.so.6", "libXdmcp.so.6", "libXau.so.6", "libmad.so.0", "libts-1.0.so.0",
}
BRIDGE_SYMBOLS = {
    "atan2f", "cosf", "pow", "powf", "sin", "sincosf", "sinf",
    "__strtof_l", "__strtod_l", "strtold_l",
    "Mix_OpenAudio", "Mix_LoadMUS", "Mix_PlayMusic",
}
# Each label is referenced by both the main and paused Options menus. The
# address pairs are the ARM MOVW and MOVT instructions that load its pointer.
OPTION_LABELS = (
    (0xAF3D8, b"Movement: Left Nub", b"Movement: Left Stick",
     ((0x21690, 0x216A0), (0x220D0, 0x220E0))),
    (0xAF3EC, b"Movement: Right Nub", b"Movement: Right Stick",
     ((0x216C0, 0x216D0), (0x220A0, 0x220B0))),
    (0xAF410, b"Movement: ABXY Buttons", b"Movement: Face Buttons",
     ((0x215B0, 0x215C0), (0x21F80, 0x21F90))),
    (0xAF428, b"Firing: Left Nub", b"Firing: Left Stick",
     ((0x21640, 0x21648), (0x22040, 0x22048))),
    (0xAF43C, b"Firing: Right Nub", b"Firing: Right Stick",
     ((0x21620, 0x21628), (0x22020, 0x22028))),
    (0xAF460, b"Firing: ABXY Buttons", b"Firing: Face Buttons",
     ((0x213E0, 0x213E8), (0x21FD0, 0x21FD8))),
)
PROGRAM = struct.Struct("<8I")
SECTION = struct.Struct("<10I")
SYMBOL = struct.Struct("<IIIBBH")
DYNAMIC = struct.Struct("<II")


def align(value, boundary):
    return (value + boundary - 1) & -boundary


def read_string(table, offset):
    return table[offset:table.index(0, offset)].decode("ascii")


def patch_menu_labels(data, text, rodata, address):
    def replace_word(instruction, before, after):
        offset = text[4] + instruction - text[3]
        if struct.unpack_from("<I", data, offset)[0] != before:
            raise ValueError(f"unexpected menu instruction at 0x{instruction:x}")
        struct.pack_into("<I", data, offset, after)

    def move_immediate(opcode, value):
        return opcode | (value & 0xf000) << 4 | (value & 0xfff)

    labels = bytearray()
    for original, before, after, references in OPTION_LABELS:
        offset = rodata[4] + original - rodata[3]
        if data[offset:offset + len(before) + 1] != before + b"\0":
            raise ValueError(f"unexpected Options label at 0x{original:x}")
        replacement = address + len(labels)
        labels.extend(after + b"\0")
        for low, high in references:
            replace_word(low, move_immediate(0xe3002000, original & 0xffff),
                         move_immediate(0xe3002000, replacement & 0xffff))
            replace_word(high, move_immediate(0xe3402000, original >> 16),
                         move_immediate(0xe3402000, replacement >> 16))

    # The highlight widths are one character wider than their labels. Reuse
    # existing return cases where possible, including cases shared by other menus.
    replace_word(0x21230, 0x211C0, 0x21258)  # Movement left uses width 21.
    replace_word(0x21250, 0xe3a00014, 0xe3a00016)  # Movement right uses width 22.
    replace_word(0x21210, 0x21260, 0x211C0)  # Firing left uses width 19.
    replace_word(0x21214, 0x211F0, 0x21260)  # Firing right uses the freed return case.
    replace_word(0x21260, 0xe3a00011, 0xe3a00014)  # Firing right uses width 20.
    # Move the entire name from y=192 to 208 so the pointer clears the
    # descender in "your". Keep NAME_Y in scores.c aligned with this.
    replace_word(0x21d9c, 0xe3441340, 0xe3441350)
    return labels


def patch_credits(data, text, code_load, next_load_offset):
    icon_setup = 0x21e68
    icon_y = 0x21e78
    icon_movw = 0xe30f2688  # movw r2, #0xf688, the low half of the Icon string address
    print_text = 0xed90  # glPrintf(float x, float y, const char *format, ...)
    entry = code_load[2] + code_load[4]
    position = code_load[1] + code_load[4]

    def branch(opcode, address, target):
        return opcode | (((target - address - 8) >> 2) & 0xffffff)

    # The text advances in 32-pixel steps. Leave a blank row after Attribution
    # at y=320 and another before the icon credit, moved from y=416 to y=480.
    lines = ((384.0, b"MiSTerFPGA/PinedraGPU port:\0"),
             (416.0, b"Turbochop via Codex\0"))
    code_size = (5 * len(lines) + 2) * 4
    words = []
    strings = bytearray()
    for y, label in lines:
        pc = entry + 4 * len(words)
        string_offset = entry + code_size + len(strings) - (pc + 12 + 8)
        y_hi = struct.unpack("<H", struct.pack("<f", y)[2:])[0]
        words.extend((0xe3a00000,                       # mov r0, #0 (x)
                      0xe3a01000,                       # mov r1, #0
                      0xe3401000 | (y_hi & 0xf000) << 4 | (y_hi & 0xfff),  # movt r1, y
                      0xe28f2000 | string_offset,       # adr r2, label
                      branch(0xeb000000, pc + 16, print_text)))
        strings.extend(label)
    words.extend((icon_movw, branch(0xea000000, entry + code_size - 4, icon_setup + 4)))
    block = struct.pack(f"<{len(words)}I", *words) + strings

    hook = text[4] + icon_setup - text[3]
    icon_y_offset = text[4] + icon_y - text[3]
    if (struct.unpack_from("<I", data, hook)[0] != icon_movw
            or struct.unpack_from("<I", data, icon_y_offset)[0] != 0xe34413d0):
        raise ValueError("unexpected Credits icon setup")
    if (code_load[4] != code_load[5] or position + len(block) > next_load_offset
            or any(data[position:position + len(block)])):
        raise ValueError("unexpected padding after the executable segment")
    struct.pack_into("<I", data, hook, branch(0xea000000, icon_setup, entry))
    struct.pack_into("<I", data, icon_y_offset, 0xe34413f0)  # movt r1, #0x43f0 (480.0f)
    data[position:position + len(block)] = block
    return code_load[4] + len(block)


def patch(original):
    digest = hashlib.sha256(original).hexdigest()
    if digest != ORIGINAL_SHA256:
        raise ValueError(f"unexpected executable SHA-256 {digest}")
    data = bytearray(original)
    previous = b"Press L/R triggers to change modes\0"
    if data.count(previous) != 1:
        raise ValueError("unexpected score list controls")
    data = data.replace(previous, b" Press LB/RB to change game modes".ljust(len(previous), b"\0"))
    _, _, _, _, _, phoff, shoff, _, _, phsize, phnum, shsize, shnum, shnames = (
        struct.unpack_from("<16sHHIIIIIHHHHHH", data)
    )
    assert phsize == PROGRAM.size and shsize == SECTION.size
    program_headers = [PROGRAM.unpack_from(data, phoff + i * phsize) for i in range(phnum)]
    section_headers = [SECTION.unpack_from(data, shoff + i * shsize) for i in range(shnum)]

    def content(section):
        return data[section[4]:section[4] + section[5]]

    section_names = content(section_headers[shnames])
    sections = {read_string(section_names, sh[0]): (index, sh)
                for index, sh in enumerate(section_headers)}
    _, dynsym = sections[".dynsym"]
    str_index, dynstr = sections[".dynstr"]
    _, versym = sections[".gnu.version"]
    _, dynamic = sections[".dynamic"]
    names = content(dynstr)

    def append_name(name):
        offset = len(names)
        names.extend(name.encode("ascii") + b"\0")
        return offset

    replaced = []
    for index in range(dynsym[5] // SYMBOL.size):
        offset = dynsym[4] + index * SYMBOL.size
        name_offset, _, _, _, _, section_id = SYMBOL.unpack_from(data, offset)
        name = read_string(names, name_offset)
        if section_id or not (name.startswith(("egl", "gl", "X")) or name in BRIDGE_SYMBOLS):
            continue
        alias = "sg_" + name
        struct.pack_into("<I", data, offset, append_name(alias))
        struct.pack_into("<H", data, versym[4] + 2 * index, 1)
        replaced.append(alias)

    # Keep all load addresses in the original executable stable. Reuse the
    # PT_NOTE slot for a read-only segment holding the string table and Options labels.
    loads = [ph for ph in program_headers if ph[0] == 1]
    code_load = next(ph for ph in loads if ph[6] == 5)
    next_load_offset = min(ph[1] for ph in loads if ph[1] > code_load[1])
    code_load_size = patch_credits(data, sections[".text"][1], code_load, next_load_offset)
    segment_alignment = max(ph[7] for ph in loads)
    segment_offset = align(len(data), segment_alignment)
    segment_vaddr = align(max(ph[2] + ph[5] for ph in loads), segment_alignment)
    shim_name = append_name(SHIM)
    interp_offset = segment_offset + len(names)
    interp_vaddr = segment_vaddr + len(names)
    labels = patch_menu_labels(data, sections[".text"][1], sections[".rodata"][1],
                               interp_vaddr + len(INTERPRETER))
    segment_size = len(names) + len(INTERPRETER) + len(labels)
    data.extend(bytes(segment_offset - len(data)))
    data.extend(names)
    data.extend(INTERPRETER)
    data.extend(labels)
    for index, ph in enumerate(program_headers):
        offset = phoff + index * phsize
        if ph == code_load:
            PROGRAM.pack_into(data, offset, *ph[:4], code_load_size, code_load_size, *ph[6:])
        elif ph[0] == 4:  # PT_NOTE
            PROGRAM.pack_into(data, offset, 1, segment_offset, segment_vaddr,
                              segment_vaddr, segment_size, segment_size, 4, segment_alignment)
        elif ph[0] == 3:  # PT_INTERP
            PROGRAM.pack_into(data, offset, 3, interp_offset, interp_vaddr, interp_vaddr,
                              len(INTERPRETER), len(INTERPRETER), 4, 1)

    def move_section(index, section, offset, address, size):
        updated = list(section)
        updated[3:6] = address, offset, size
        SECTION.pack_into(data, shoff + index * shsize, *updated)

    move_section(str_index, dynstr, segment_offset, segment_vaddr, len(names))
    move_section(*sections[".interp"], interp_offset, interp_vaddr, len(INTERPRETER))
    entries = [(1, shim_name)]
    removed = set()
    for tag, value in DYNAMIC.iter_unpack(content(dynamic)):
        if tag == 0:
            break
        if tag == 1:
            library = read_string(names, value)
            if library in REMOVE_LIBRARIES:
                removed.add(library)
                continue
        if tag == 5:  # DT_STRTAB
            value = segment_vaddr
        elif tag == 10:  # DT_STRSZ
            value = len(names)
        entries.append((tag, value))
    if removed != REMOVE_LIBRARIES or len(replaced) != 89:
        raise ValueError(f"unexpected import layout: {removed=}, {len(replaced)=}")
    patched_dynamic = b"".join(DYNAMIC.pack(*entry) for entry in entries)
    data[dynamic[4]:dynamic[4] + dynamic[5]] = patched_dynamic.ljust(dynamic[5], b"\0")
    return data


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("original", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    if args.original.resolve() == args.output.resolve():
        parser.error("the output must be a separate file")
    args.output.write_bytes(patch(args.original.read_bytes()))
