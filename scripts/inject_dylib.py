#!/usr/bin/env python3
"""Inyecta una LC_LOAD_DYLIB en un Mach-O (thin o fat) sin dependencias externas.
Uso: python3 inject_dylib.py <binario> <ruta_dylib> [--out salida]
Tras inyectar, re-firmar con: ldid -S <binario>
"""
import struct
import sys

MH_MAGIC_64 = 0xFEEDFACF
FAT_MAGIC = 0xCAFEBABE
FAT_MAGIC_64 = 0xCAFEBABF
LC_SEGMENT_64 = 0x19
LC_LOAD_DYLIB = 0xC
LC_LOAD_WEAK_DYLIB = 0x80000018


def align8(n):
    return (n + 7) & ~7


def slice_info(buf, base):
    magic, cputype, cpusubtype, filetype, ncmds, sizeofcmds, flags, res = struct.unpack_from("<IIIIIIII", buf, base)
    if magic != MH_MAGIC_64:
        raise SystemExit("No es Mach-O 64-bit little-endian (magic %#x)" % magic)
    lcs = []
    off = base + 32
    for _ in range(ncmds):
        cmd, cmdsize = struct.unpack_from("<II", buf, off)
        lcs.append((cmd, cmdsize, off))
        off += cmdsize
    return ncmds, sizeofcmds, lcs


def dylib_names(buf, lcs):
    names = []
    for cmd, cmdsize, off in lcs:
        if cmd in (LC_LOAD_DYLIB, LC_LOAD_WEAK_DYLIB):
            str_off = struct.unpack_from("<I", buf, off + 8)[0]
            raw = bytes(buf[off + str_off: off + cmdsize])
            names.append(raw.split(b"\0", 1)[0].decode("utf-8", "replace"))
    return names


def min_section_offset(buf, lcs):
    limit = None
    for cmd, cmdsize, off in lcs:
        if cmd != LC_SEGMENT_64:
            continue
        nsects = struct.unpack_from("<I", buf, off + 64)[0]
        sec_off = off + 72
        for _ in range(nsects):
            s_offset = struct.unpack_from("<I", buf, sec_off + 48)[0]
            if s_offset > 0 and (limit is None or s_offset < limit):
                limit = s_offset
            sec_off += 80
    return limit


def inject_slice(buf, base, limit_abs, dylib_path):
    ncmds, sizeofcmds, lcs = slice_info(buf, base)
    if dylib_path in dylib_names(buf, lcs):
        return False
    name = dylib_path.encode("utf-8") + b"\0"
    cmdsize = align8(24 + len(name))
    insert_at = base + 32 + sizeofcmds
    limit = min_section_offset(buf, lcs)
    limit = base + limit if limit is not None else limit_abs
    if insert_at + cmdsize > limit:
        raise SystemExit(
            "Sin espacio para el load command (necesito %d bytes en 0x%x, limite 0x%x). "
            "Usa un binario con mas slack o insert_dylib en macOS." % (cmdsize, insert_at, limit))
    cmd = struct.pack("<IIIIII", LC_LOAD_DYLIB, cmdsize, 24, 2, 0x00010000, 0x00010000)
    blob = cmd + name + b"\0" * (cmdsize - len(cmd) - len(name))
    buf[insert_at: insert_at + cmdsize] = blob
    struct.pack_into("<I", buf, base + 16, ncmds + 1)
    struct.pack_into("<I", buf, base + 20, sizeofcmds + cmdsize)
    return True


def main():
    argv = sys.argv[1:]
    out = None
    if "--out" in argv:
        i = argv.index("--out")
        out = argv[i + 1]
        del argv[i:i + 2]
    if len(argv) < 2:
        raise SystemExit("uso: inject_dylib.py <binario> <ruta_dylib> [--out salida]")
    bin_path, dylib_path = argv[0], argv[1]
    with open(bin_path, "rb") as f:
        data = bytearray(f.read())

    magic_be = struct.unpack_from(">I", data, 0)[0]
    if magic_be == FAT_MAGIC:
        nfat = struct.unpack_from(">I", data, 4)[0]
        for i in range(nfat):
            off, size = struct.unpack_from(">II", data, 8 + i * 20 + 8)
            changed = inject_slice(data, off, off + size, dylib_path)
            print("slice fat %d (off 0x%x): %s" % (i, off, "inyectada" if changed else "ya estaba"))
    elif magic_be == FAT_MAGIC_64:
        nfat = struct.unpack_from(">I", data, 4)[0]
        for i in range(nfat):
            off, size = struct.unpack_from(">QQ", data, 8 + i * 32 + 8)
            changed = inject_slice(data, off, off + size, dylib_path)
            print("slice fat64 %d (off 0x%x): %s" % (i, off, "inyectada" if changed else "ya estaba"))
    else:
        changed = inject_slice(data, 0, len(data), dylib_path)
        print("thin: %s" % ("inyectada" if changed else "ya estaba"))

    dst = out or bin_path
    with open(dst, "wb") as f:
        f.write(data)
    print("escrito:", dst)


if __name__ == "__main__":
    main()
