#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Saadet's PPG data from the builder's own dump of a PPG Wave 2.2 (V3 EPROMs), for the .rfm1.

Saadet's tools (tools/gen_ppg_waves.py, gen_ppg_factory.py) read the author's private images: a joined wave image, the V5
OS and the V3 dump. This writes the same two headers into build/gen, with Saadet's own writers and checksums, from:
  w22_341 / 361 / 381 / 3E1 .bin   the V3 EPROMs (Intel HEX): the wavetables and the piano (381), the saxophone (3E1);
                                   each joined piece has the checksum Saadet's tools ask for
  the envelopes' rate tables       the V3 OS's, 0xE000 (the waits) and 0xE020 (the fractions), as its rate routine loads
                                   them (ldx at 0xD1B0 and 0xD1B9); eng_ppg.c: "the V3 OS (whose tables are the V5's)"
  ppg22-factory.syx                the author's factory bank (its checksum), with ppg22-factory-names.txt if there is one, or
  ppg22-factory-tape.syx           another factory bank in the same framing, decoded from PPG's factory data tape
                                   (w22_fact.wav: the tape's own checksum byte agrees); its programs have no names, so
                                   "PROGRAM nn"
The data is PPG's: the folder and the headers are never committed.

    saadet_ppg.py <cores/saadet> <the folder>
"""
import hashlib
import os
import sys
from pathlib import Path

TAPE_SHA256 = "e7249e0912e16774dbba9d67821279cd228183ca5db13389a2c46105dfcf3282"
E3_SHA256 = "52bc5b62ad7d46b064200294cc7d48d385914cb6fe01f74aa4ddcf0f3611d37c"  # w22_3E1's 8 KiB: the OS's top EPROM


def main(tree, rom):
    tree, rom = Path(tree).resolve(), Path(rom)
    gen = tree / "build/gen"
    bank, tape = rom / "ppg22-factory.syx", rom / "ppg22-factory-tape.syx"
    os.environ["SAADET_PPG_FACTORY"] = str(bank if bank.exists() else tape)
    sys.path.insert(0, str(tree / "tools"))
    import gen_ppg_factory as fac
    import gen_ppg_waves as wav

    def sha(b):
        return hashlib.sha256(b).hexdigest()

    e = {n: wav.intel_hex((rom / f"w22_{n}.bin").read_text("ascii")) for n in ("341", "361", "381", "3E1")}
    img, smp = (e["341"] + e["361"] + e["381"])[:wav.SIZE], e["381"][:4096] + e["3E1"][0x1000:0x1F00]
    if sha(img) != wav.SHA256 or sha(smp[:4096]) != wav.PIANO_SHA256 or sha(smp[4096:]) != wav.SAX_SHA256:
        raise SystemExit(f"saadet_ppg: the EPROMs in {rom} are not the PPG Wave 2.2 V3's")
    if sha(e["3E1"]) != E3_SHA256:
        raise SystemExit("saadet_ppg: w22_3E1 is not the V3 OS's")
    wav.envelope_tables = lambda: (list(e["3E1"][32:64]), list(e["3E1"][:32]))     # (fractions, waits)
    wav.samples = lambda: smp
    if not bank.exists():
        fac.SHA256 = TAPE_SHA256
    src, rows = fac.presets()
    if len(rows) != fac.NPROG:
        raise SystemExit(f"saadet_ppg: no factory bank in {rom}")
    for name, text in (("ppg_rom.h", wav.header(img)), ("ppg_factory.h", fac.header(src, rows))):
        (gen / name).write_text(text)
    print(f"saadet_ppg: PPG's wavetables, envelopes, natural sounds and {len(rows)} programs from {rom} ({src.name})")


if __name__ == "__main__":
    main(*sys.argv[1:3])
