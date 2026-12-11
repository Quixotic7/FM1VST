#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""BB1's firmware as one host unit for the bb1 core (core-glue/bigbeat/core_bb1.cmake), after the author's own browser
build (big-beat/emulator/compile.py, host_prep.py, emu-release.c; tests/emu/README.md), whose steps it repeats:

  flags   big-beat/emulator/flags.txt, the composition-21 recipe's extra -D flags, then the release's candidate
          defines (RELEASE-BUILD-PINS.json: BB_* and FELUCCA_ID, as build23.py applies them to the device build)
  units   the recipe's link order, edited as compile.py and build23.py edit it (bb_fxbus for bb_echo + bb_spring,
          the 2.3 units); each unit's source from its cmds-r4-onepass command (the 2.3 units from bb_echo's); a
          source already in the preprocessed felucca.c is not compiled again; 909 units keep their own -D's
  unity   firmware/src/felucca.c preprocessed with those flags, then host_prep.py's rewrites (the pi32v2 inline
          assembly becomes a compiler barrier, the panel's SPI calls go to the host's ST7789), then emu-release.c
          appended (@PRODUCT@ / @DISPLAY_NAME@ filled, its export attributes dropped: the core calls it)

What differs from the author's browser build, all for a module whose memory is at most 32 MiB (docs/RFM1-FORMAT.md):
  - the XIP window (CPU 0x02000000 = flash 0x4000, hal/fm1_xip.h) is the core's NOR image (common/nor.c,
    fm1nor_image): its literals (0x02000000u .. 0x02100000u) become addresses in it; the FM-1's register windows and RAM
    (0x10000 .. 0x01F00000) stay plain zeroed memory below and around the program, as compile.py has them (the
    glue links with a global base above the low windows: core_bb1.cmake);
  - the flash driver's three primitives (fl_read_ram, fl_erase4k_ram, fl_write) are the NOR image's operations,
    as host_prep.py does for the author's test builds (BB_EMU_TEST), so saves persist;
  - the MASTER pot (fm1_adc_read) is the host's.

usage: bb1_prep.py flags <src> -                          the firmware's -D flags (one a line)
       bb1_prep.py units <src> <emcc>                      the separately compiled units (one source path a line)
       bb1_prep.py unity <src> <emcc> <out.c> [<units.txt>]  the unity file (and a check of the units list)"""
import json
import re
import subprocess
import sys
from pathlib import Path


def config(src):
    emu = src / 'big-beat/emulator'
    recipe = json.loads((src / 'big-beat/integration/build/recipes/composition-21/recipe.json').read_text())
    pins = json.loads((src / 'RELEASE-BUILD-PINS.json').read_text())
    flags = [f for f in (emu / 'flags.txt').read_text().split() if not f.startswith('-DFELUCCA_ID=')]
    flags += [f for f in recipe['extra_flags'] if f.startswith('-D')]
    defines = dict(pins['candidate_defines'])
    defines['FELUCCA_ID'] = json.dumps(pins['product'])
    flags = [f for f in flags if not (f.startswith('-D') and f[2:].split('=', 1)[0] in defines)]
    flags += ['-D%s=%s' % (k, v) for k, v in sorted(defines.items())]
    inc = ['-I' + str(src / d) for d in ('firmware/hal', 'firmware/src', 'build/gen', 'firmware/src/bb',
                                         'firmware/src/bb/x0x')]
    order = [n for n in recipe['link_order'] if n not in ('bb_echo', 'bb_spring')]
    order.insert(order.index('bb_output'), 'bb_fxbus')
    for unit in ('bb_dillo_kick', 'bb_learn_report', 'bb_screen_cast', 'bb_editor', 'bb_editor_snapshot'):
        if unit not in order:
            order.insert(order.index('bb_wire') + 1, unit)
    if 'bb_profile' not in order:
        order.insert(order.index('bb_audio') + 1, 'bb_profile')
    derived = {'bb_fxbus', 'bb_dillo_kick', 'bb_learn_report', 'bb_screen_cast', 'bb_editor',
               'bb_editor_snapshot', 'bb_profile'}
    units = []
    for unit in order:
        if unit == 'main':
            continue
        base = 'bb_echo' if unit in derived else unit
        cmd = json.loads((src / 'big-beat/integration/build/cmds-r4-onepass' / (base + '-o-command.json')).read_text())
        if unit in derived:
            cmd = [x.replace(base, unit) for x in cmd]
        for path in cmd:
            if path.startswith('/work/source/') and path.endswith('.c'):
                defs = [x for x in cmd if x.startswith('-Ddrum909_') or
                        x in ('-DBB909_EXTERNAL_PCM=1', '-DBB909_EXTERNAL_TABLES=1')]
                units.append((path[len('/work/source/'):], defs))
    pins_version = pins['version']
    return flags, inc, units, pins_version


def preprocess(src, emcc, flags, inc):
    p = subprocess.run([emcc, '-E', '-w', *inc, *flags, str(src / 'firmware/src/felucca.c')],
                       capture_output=True, text=True)
    if p.returncode:
        sys.exit('bb1_prep: preprocessing felucca.c failed:\n' + p.stderr[-4000:])
    return p.stdout


def separate(src, pre, units):
    out = []
    for f, defs in units:
        if not (src / f).is_file():
            continue
        if re.search(r'^# [0-9]+ "' + re.escape(str(src / f)) + '"', pre, re.M):
            continue
        out.append((f, defs))
    return out


def sub(pattern, repl, text, count, flags=0):
    new, n = re.subn(pattern, repl, text, flags=flags)
    if n != count:
        sys.exit('bb1_prep: %r matched %d times, not %d (a new pin: check the glue)' % (pattern, n, count))
    return new


def body(s, name, new_body):
    m = re.search(r'\b' + name + r'\((?:[^)]*)\)\s*\{', s)
    if not m:
        sys.exit('bb1_prep: no function %s (a new pin: check the glue)' % name)
    i = m.end()
    depth = 1
    while depth:
        depth += {'{': 1, '}': -1}.get(s[i], 0)
        i += 1
    return s[:m.end()] + new_body + '}' + s[i:]


def unity(src, pre):
    s = pre
    # host_prep.py, step 1: the inline assembly
    s = sub(r'__asm__ volatile\("%0 = icfg" : "=r"\(v\)\);', 'v=0;', s, 1)
    asm = r'__asm__ volatile\("(csync|ssync|cli|csync\\n\\tsti|icfg = %0|flushinv \[%0\])"'
    s = sub(asm, '__asm__ volatile(""', s, len(re.findall(asm, s)))
    s = sub(r'__asm__ volatile\("goto 2f\\n1:\\n\\tnop\\n\\t%0 \+= 1\\n2:\\n\\tif \(%0 != 0\) goto 1b"',
            '__asm__ volatile(""', s, 1)
    left = [m for m in re.findall(r'__asm__ volatile\("([^"]*)"', s) if m]
    if left:
        sys.exit('bb1_prep: inline assembly left: %r' % left)
    # host_prep.py, step 2: the panel's SPI
    s = body(s, 'fm1_lcd_wait', ' return; ')
    s = body(s, 'fm1_lcd_send_cmd', ' host_panel_cmd(c); ')
    s = body(s, 'fm1_lcd_send_data', ' host_panel_data(p, n); ')
    # the flash primitives: the NOR image (host_prep.py's BB_EMU_TEST rewrite, on common/nor.c)
    s = body(s, 'fl_read_ram', ' return bb1_fl_read(off, dst, n); ')
    s = body(s, 'fl_erase4k_ram', ' if (took_us) *took_us = 0; return bb1_fl_erase(off); ')
    s = body(s, 'fl_write', ' return bb1_fl_write(off, src_ram, n); ')
    # the MASTER pot
    s = body(s, 'fm1_adc_read', ' return bb1_adc(ch); ')
    # the XIP window: the NOR image (flash 0x4000 at CPU 0x02000000)
    # (the window's spelling in hal/: 0x02xxxxxxu, lower-case u: fm1_xip.h, fm1_sys.h, fm1_guard.h, pack_constants.h;
    # the firmware's UINT32_C bit flags are 0x02000000U and stay)
    xip = r'\b0x02(0[0-9A-Fa-f]{5}|100000)u\b'
    s = sub(xip, lambda m: '((uint32_t)(uintptr_t)bb1_xip0 + 0x%su)' % m.group(1), s, len(re.findall(xip, s)))
    identity = json.loads((src / 'big-beat/identity.json').read_text())
    pins = json.loads((src / 'RELEASE-BUILD-PINS.json').read_text())
    adapter = (src / 'big-beat/emulator/emu-release.c').read_text()
    adapter = adapter.replace('@PRODUCT@', pins['product']).replace('@DISPLAY_NAME@', identity['display_name'])
    adapter = sub(r'#define EMU_EXPORT\(n\) __attribute__\(\(export_name\(#n\)\)\)',
                  '#define EMU_EXPORT(n) __attribute__((unused))', adapter, 1)
    proto = ('/* generated by core-glue/bigbeat/bb1_prep.py from the pinned BB1 tree: do not edit */\n'
             'void host_panel_cmd(unsigned c); void host_panel_data(const void *p, unsigned n);\n'
             'extern unsigned char *const bb1_xip0;\n'
             'int bb1_fl_read(unsigned off, void *dst, unsigned n); int bb1_fl_erase(unsigned off);\n'
             'int bb1_fl_write(unsigned off, const void *src, unsigned n); int bb1_adc(unsigned ch);\n')
    return proto + s + '\n#line 1 "big-beat/emulator/emu-release.c"\n' + adapter


def main():
    mode, src, emcc = sys.argv[1], Path(sys.argv[2]).resolve(), sys.argv[3]
    flags, inc, units, _ = config(src)
    if mode == 'flags':
        print('\n'.join(dict.fromkeys(flags)))
        return
    pre = preprocess(src, emcc, flags, inc)
    sep = separate(src, pre, units)
    if mode == 'units':
        for f, defs in sep:
            print(' '.join([f] + defs))
        return
    out = Path(sys.argv[4])
    if len(sys.argv) > 5:
        want = [l.strip() for l in Path(sys.argv[5]).read_text().splitlines() if l.strip() and not l.startswith('#')]
        got = [' '.join([f] + defs) for f, defs in sep]
        if want != got:
            sys.exit('bb1_prep: the separately compiled units changed (a new pin: check the glue): %r' %
                     sorted(set(want) ^ set(got)))
    text = unity(src, pre)
    if not out.exists() or out.read_text() != text:
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(text)


if __name__ == '__main__':
    main()
