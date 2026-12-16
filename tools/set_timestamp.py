"""Post-link step: pin the PE link timestamp to the original hourai.dll value.

The original's timestamp 0x6ACDBC39 (2026-10-13 05:06:01 UTC) is a real link time, not /Brepro, and MSVC link.exe
has no switch to set an arbitrary one. It is stored in exactly two places (verified against the original: the
byte pattern occurs only at these two offsets):
  1. IMAGE_FILE_HEADER.TimeDateStamp
  2. TimeDateStamp of every IMAGE_DEBUG_DIRECTORY entry (here a single type-13 POGO entry)
The export directory TimeDateStamp is 0xFFFFFFFF and the resource directory's is 0 in both builds, so they are left
alone. The optional-header CheckSum is 0 in the original; if it is ever non-zero in the input this script refuses,
because the checksum would then need recomputing.

Usage: python -I tools/set_timestamp.py <dll> [hex_timestamp]
"""
import struct
import sys

DEFAULT_TS = 0x6ACDBC39


def main():
    path = sys.argv[1]
    ts = int(sys.argv[2], 16) if len(sys.argv) > 2 else DEFAULT_TS
    d = bytearray(open(path, "rb").read())
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    if d[pe:pe + 4] != b"PE\0\0":
        raise SystemExit("not a PE file")
    nsec = struct.unpack_from("<H", d, pe + 6)[0]
    ohsize = struct.unpack_from("<H", d, pe + 20)[0]
    oh = pe + 24
    if struct.unpack_from("<H", d, oh)[0] != 0x10B:
        raise SystemExit("expected PE32")
    if struct.unpack_from("<I", d, oh + 64)[0] != 0:
        raise SystemExit("CheckSum is non-zero; it would need recomputing")
    secs = [struct.unpack_from("<8sIIII", d, oh + ohsize + 40 * i) for i in range(nsec)]

    def off(rva):
        for _, vs, va, rs, rp in secs:
            if va <= rva < va + max(vs, rs):
                return rp + rva - va
        raise ValueError(hex(rva))

    old = struct.unpack_from("<I", d, pe + 8)[0]
    struct.pack_into("<I", d, pe + 8, ts)
    drva, dsize = struct.unpack_from("<II", d, oh + 96 + 8 * 6)   # IMAGE_DIRECTORY_ENTRY_DEBUG
    n = 0
    if drva:
        base = off(drva)
        for k in range(dsize // 28):
            struct.pack_into("<I", d, base + 28 * k + 4, ts)
            n += 1
    open(path, "wb").write(d)
    print(f"{path}: TimeDateStamp {old:#010x} -> {ts:#010x} (file header + {n} debug entr{'y' if n == 1 else 'ies'})")


if __name__ == "__main__":
    main()
