#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CUMBIA's user sample slots for the glue: the three the author's web installer writes after the firmware
(web/index_pkg.html: USR1 = KIT_PERC, USR2 = GRITOS, USR3 = GRITOS2), taken from the pinned tree's web/kit_perc.js (its
tools/gen_kit.py over assets/perc, the author's own sample library, preloaded at his request on RemoteFM1FW issue 13,
2026-12-13) and web/gritos.js (its tools/gen_gritos.py over assets/voz/, the author's own recordings, GPL-3.0-only with
the rest of the tree), and checked as the firmware checks a slot (eng_sample.c smp_user_scan, editor.c: magic "FSMP", version 1, 1..16 zones, the data's
CRC-32 in the header). Writes a C header with the header and data bytes of each slot.

    cumbia_gritos.py <cores/cumbia-fm1> <out.h>
"""
import base64
import re
import struct
import sys
import zlib
from pathlib import Path

SLOT_SIZE, SLOT_DATA, HDR = 0x14000, 512, 480     # eng_sample.c SMP_USER_SIZE, SMP_USER_DATA, sizeof smp_user_hdr_t


def slots(src):
    out = []
    for f, var, slot in (("kit_perc.js", "KIT_PERC", 0), ("gritos.js", "GRITOS", 1), ("gritos.js", "GRITOS2", 2)):
        js = (src / "web" / f).read_text()
        m = re.search(r"const %s = \{name: '([^']*)', hdr: '([^']*)',\s*data: '([^']*)'\};" % var, js)
        if not m:
            raise SystemExit(f"cumbia_gritos: {var} not in web/{f}")
        name, hdr, data = m.group(1), base64.b64decode(m.group(2)), base64.b64decode(m.group(3))
        magic, ver, nz = struct.unpack_from("<IHB", hdr, 0)
        dlen, crc = struct.unpack_from("<II", hdr, 16)
        if (len(hdr) != HDR or magic != 0x504D5346 or ver != 1 or not 1 <= nz <= 16 or dlen != len(data)
                or dlen > SLOT_SIZE - SLOT_DATA or zlib.crc32(data) != crc or hdr[8:16].rstrip(b"\0").decode() != name):
            raise SystemExit(f"cumbia_gritos: {var} is not a valid slot")
        out.append((var, slot, name, hdr, data))
    return out


def carray(b):
    return ",\n".join(", ".join("0x%02X" % x for x in b[i:i + 24]) for i in range(0, len(b), 24))


def main():
    src, dst = Path(sys.argv[1]), Path(sys.argv[2])
    s = "/* cumbia_gritos.py from web/kit_perc.js and web/gritos.js: the user sample slots as the installer writes them */\n"
    for var, slot, name, hdr, data in slots(src):
        v = var.lower()
        s += f"#define CUMBIA_{var}_SLOT {slot}u   /* {name}: {len(data)} B */\n"
        s += f"static const uint8_t cumbia_{v}_hdr[{len(hdr)}] = {{\n{carray(hdr)}}};\n"
        s += f"static const uint8_t cumbia_{v}_data[{len(data)}] = {{\n{carray(data)}}};\n"
    dst.parent.mkdir(parents=True, exist_ok=True)
    tmp = dst.with_suffix(".tmp")
    tmp.write_text(s)
    tmp.replace(dst)


if __name__ == "__main__":
    main()
