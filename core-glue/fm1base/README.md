# core-glue/fm1base: fm1-base apps

| core | firmware | submodule | licence |
|---|---|---|---|
| `amb` | AMB-1 1.3.1 | `cores/fm1-amb` @ v1.3.1 (285215a), with `base` = fm1-base @ 9bca715, `base/bsp` = felucca-bsp @ f878800 | MPL-2.0 |
| `loom` | LOOM-8 0.14 | `cores/fm1-loom` @ v0.14 (faf459d), with `base` = fm1-base @ 317cb86, `base/bsp` = felucca-bsp @ 5b0879b | GPL-3.0-only as a whole (MPL-2.0 files, GPL-3.0-only acid and 909 models; fm1-base MPL-2.0); un-gated 2026-10-21 (the owner's call: the 909 hi-hat) |
| `mutabledreams` | Mutable Dreams 1.4 | `cores/mutable-dreams` @ v1.4 (0321551), fm1-base and felucca-bsp vendored in it (no submodules) | GPL-3.0-only combined (app also MIT; Mutable Instruments code MIT; fm1-base MPL-2.0) |
| `remotefm1` | RemoteFM1 0.3.1 (Quixotic7) | `cores/RemoteFM1` @ v0.3.1 (e6fa19d), with `base` = fm1-base @ 934e40d, `base/bsp` = felucca-bsp @ 2cd696a, both patched at build time | MPL-2.0; FM6's MSFA parts Apache-2.0; Yamaha's DX7 ROM voices compiled in from the builder's .syx files |
| `vesper` | VESPER 2.0.1 (Fat Cat Studios) | `cores/vesper-fm1` @ vesper-2.0.1 (f50977b), with `base` = fm1-base @ d8ff8f4, `base/bsp` = felucca-bsp @ 305c372 | GPL-3.0-only with the FM1 SDK linking exception (fm1-base MPL-2.0); MIT / Apache-2.0 DSP; CC0 samples |
| `berlinan` | Berlinan 0.5.1 (Jiří Píša) | `cores/fm1-berlinan` @ v0.5.1 (afe2d93), with `base` = fm1-base @ 15dff6d, `base/bsp` = felucca-bsp @ 6b087c2 (AMB-1 1.3's) | GPL-2.0-or-later; Berkeley SoftFloat 3e BSD-3-Clause; fm1-base MPL-2.0 |
| `modelar` | MODELAR 0.3 (Hirakos) | `cores/MODELAR` @ v0.3 (89475ca), with `base` = fm1-base @ 865bc2f, `base/bsp` = felucca-bsp @ 33cac69 | MPL-2.0 |
| `ctl1` | CTL-1 1.0.1 | `cores/fm1-ctl` @ v1.0.1 (2b560cf), with `base` = fm1-base @ 698e2cb, `base/bsp` = felucca-bsp @ f878800 | MPL-2.0; Sonivox EAS Apache-2.0 |
| `echofield` | ECHOFIELD FM-1 0.2.8 (Philip Bos) | `cores/echofield-fm1` @ v0.2.8 (8187473), with `base` = fm1-base @ 4039a8b, `base/bsp` = felucca-bsp @ b0b2428 | MIT; factory sounds CC0-1.0; fm1-base MPL-2.0 |
| `patchwerk` | PATCHWERK 1.0.3 (Matt Kuebrich) | `cores/patchwerk` @ v1.0.3 (6f91629), fm1-base and felucca-bsp vendored in it under `base/`, its patches applied (no submodules) | GPL-3.0-only (fm1-base, felucca-bsp MPL-2.0; ymfm and MAME uPD933 ports BSD-3-Clause; SEA MIT); app.c built with PLAT_HOST as fm1-base's host build; compiled in: the CZ module's INTERNAL bank (assets/cz/INTERNAL.syx: 64 voices under Casio CZ factory names, 16 PATCHWERK's), the FM-DX bank (assets/dx), the SAMPLER's BREAK (web/break_src.json); not gated |
| `mightyarp` | Mighty Arp 1.5 (Nick Culbertson) | `cores/FM1-Mighty-Arp` @ v1.5 (1283d87), with `base` = fm1-base @ b0976f2, `base/bsp` = felucca-bsp @ 5b0879b | MPL-2.0 |
| `hadal1` | HADAL-1 1.0.1 (Polystellarflow) | `cores/hadal-1` @ v1.0.1 (7909c72), fm1-base and felucca-bsp vendored in it under `base/` (no submodules) | MPL-2.0 |
| `morse` | MORSE 0.6 (Da-Wei Lee) | `cores/fm1-morse` @ v0.6 (60f76cf), with `fm1-base` = fm1-base @ c8e0599, `fm1-base/bsp` = felucca-bsp @ 18eadad | GPL-3.0-or-later (common/ MIT; fm1-base MPL-2.0) |
| `golf` | Golf 1.0 (BARNIR) | `cores/golf-fm1` @ v1.0 (8396679), no fm1-base of its own: `cores/golf-fm1-base` = fm1-base @ 68fdaf8 beside it, with `bsp` = felucca-bsp @ 18eadad | MPL-2.0 (wavetables partly GPL-3.0, MIT, CC BY, CC0 by their sources; fm1-base MPL-2.0) |
| `tekstuur` | Tekstuur 2.0 (BARNIR) | `cores/tekstuur-fm1` @ v2.0 (a9fa86c), its app in `eigen/`; no fm1-base of its own: a second submodule `cores/tekstuur-fm1-base` = fm1-base @ 68fdaf8, its `bsp` = felucca-bsp @ 18eadad | MPL-2.0; sources CC0 (VSCO-2 CE, VCSL) |
| `saadet` | Saadet 1.1.0 (Kerem Kilic, Ellic Studio) | `cores/saadet` @ v1.1.0 (68f3436), no fm1-base of its own: `cores/saadet-fm1-base` = fm1-base @ 3c4a57e beside it, with `bsp` = felucca-bsp @ 41a6e86 (its tools/build_base.py pins) | MPL-2.0 (FM6 also Apache-2.0); hosted only: Roland, Sequential and Casio factory banks compiled in; the PPG engine's data from the builder's own Wave 2.2 dump (`saadet_ppg.py`, PPG_ROM_DIR) |

fm1-base is Charles Vestal's platform for FM-1 apps, X0X's `plat.h` generalised (an app is `app.h` + `app.c` and an
`fm1.toml`). A core uses the plat family's shared core (`core-glue/plat/plat_glue.h`, README there) with:

- `fm1base_hal.h`: the plat HAL half plus what fm1-base's `base/device/plat_fm1.c` reaches beyond it: the glow's two
  strengths (`fm1_led_dim_level`: DIM LO = `FM1P_LED_FAINT`, DIM HI = `FM1P_LED_DIM`), the analog rows (`fm1_an`), the
  data area read in place (`FL_XIP`: the NOR image), `plat_lock`'s interrupt switch.
- `core_<app>.c`: `base/device/unity.c`'s include list without the hardware: plat.h, the app's header, gfx.c,
  `fm1b_config.h`, storage.c (the app's `APP_STORE_MAP`), announce.c, panel.c, `radio_none.c` (no Bluetooth or WiFi),
  plat_fm1.c, lib/touch.c (with `APP_TOUCH`), app.c. The app's `o2` units are their own units.
- The generate step: fm1-base's `build.py generate()` after the globals its `main()` sets (`APP`, `CONF` from the
  app's fm1.toml, `GEN`), in one Python expression (`core_amb.cmake`).

## fm1-base 9bca715 (AMB-1 1.3.1, CTL-1 1.0.1)

fm1-base 9bca715 (and CTL-1's 698e2cb, the same device code) changed what `base/device` reaches for:

- `sys_text.c` (the platform's own screens' faces: `sys_box`, `SYS_S`, `SYS_BIG`, used by panel.c's calibration):
  included after `fm1b_config.h`, as unity.c does.
- plat_fm1.c's host reads (`plat_host_read`, `plat_host_patience`) are felucca-bsp's `chip/ota.c` (`ota_read`,
  `ota_try_ms`, `ota_deadline`, `ota_now_ms`): `common/sysex_ota.h` moves up to unity.c's place for ota.c (after
  storage.c, before announce.c and plat_fm1.c), its hooks unchanged (the identity answered, nothing written).
- The mirror's view carries the glow's LEDs (`mirror_leds` with four arguments) and the mid plane (`mirror_mid`):
  `FM1CORE_FB_MIRROR_DIM` 1 before `fm1base_hal.h` gives unity.c's four-argument stand-ins; older fm1-bases keep
  the two-argument one.
- `plat_lock.c` reads `fm1_icfg` (bit 9, interrupts on: the main loop's view; one thread here) and `plat_core`
  `fm1_cnum` (0, the first core): `fm1base_hal.h`.
- usb.c's `midi_usb_lost` (0: the link never drops) and the guard's `fm1_guard_pc_extend` (nothing to extend): in the
  core, as `core_ripple.c` has them.

## The managers' SysEx

AMB-1's page is fm1-base's installer: the M-UPGRADE identity (`FM-1_7010301`, felucca-bsp's `chip/ota.c` through
`common/sysex_ota.h`) and the crash report's log readout (`F0 7D 4C 47 F7`: `main_fm1.c log_frame` reads the
hardware's crash record and registers; the core answers "no crash recorded", then "end"); a screen reader talks to
`announce.c`. The transport and the service's place in the loop are the plat family's (`../plat/plat_sx.h`,
README there). The remote control (`7D 4C 43`, `tools/fm1_remote.py`) is not answered. The update and UBOOT keys are
not taken.

## Velocity and pressure

An app with `APP_TOUCH` (CTL-1, MONK-1; not AMB-1) reads its keys through lib/touch.c from the scan's analog
readings. The core feeds `fm1panel_t.key_vel` / `key_lean` into lib/touch.c's own host model, as fm1-base's host
simulator and browser emulator do: `app_host_key(k, vel, press)` when a key lands (velocity 100 when the host gives
none), again when its lean changes, `(k, 0, 0)` when it is let go, and `app_host_tick()` every ms while `plat_sense`
is on. `APP_TICK` apps get `app_tick()` every ms, before that ms's render. AMB-1 uses neither; the path is compiled by
`fm1base_touch_check` (core_amb.c with `APP_TOUCH`) so it keeps building.

## Licence

AMB-1, fm1-base and felucca-bsp are MPL-2.0 file by file; `base/device/announce.c` is MIT. No source file carries
the MPL's Exhibit B, "Incompatible With Secondary Licenses" (only the three LICENSE texts contain the words, as the
licence's own template; felucca-bsp's LICENSING.md says its files carry none), so the files combine with this
GPL-3.0 glue under MPL-2.0 section 3.3 and stay MPL-2.0. Not gated.

## LOOM-8

LOOM-8 (Charles Vestal's pocket groovebox: eight tracks on nine engines, a 64-step sequencer, the user sample bank) is
pinned at v0.6.1 (2026-10-22), its first release without "-beta" (the owner asked for LOOM-8 while every upstream
release was still a "-beta" tag; v0.6-beta was the pin before). Its fm1-base is newer than AMB-1's, so `fm1base_hal.h` has a second part (the mid
LED plane `fm1_led_mid`, usb.c's out-ring room, the data area's extra windows, felucca-bsp's erase and write on the
NOR image, unity.c's stand-ins for the screen mirror); AMB-1 compiles it unused.

- **One file read from the glue.** `app/app.c` includes `app/plat_loom.c` when `PLAT_HOST` is off: the second core's
  hardware (cpu1/'s mailbox registers and `.c1_text` entry, the PC limits, felucca-bsp's supplies and crash record).
  `core_loom.cmake` writes a clang VFS overlay into the build folder (`-ivfsoverlay`, which emcc takes too) so the
  compiler reads `loom_plat.c` in its place; every file of the submodule, app.c included, compiles unmodified, on
  the device's paths (plat_fm1.c; synth.c's engine order and cost model).
- **The second core** (app/cpu1/, X0X's design): `loom_plat.c` runs each job at once, in order, on the host's one
  thread, as LOOM-8's own host simulator (`app/host.c`) and browser emulator do: engine.c's split render (the upper
  half of the voices and the drum lines, then the lower half "on core 1", summed in the one-core order) gives the
  same samples as on a two-core unit. A release build (APP_VERSION not "DEV") starts with two cores; nothing gives
  them up here. The render's load is 0 % (simulated time, as the browser emulator gives it).
- **Version and identity:** build.py --release's: APP_VERSION "0.6.1", FELUCCA_ID `FM-1_10000601` (fm1.toml's
  `id_prefix` FM-1_10 + 00 06 01), derived from the cmake's version. USB product (fm1.toml `usb_product`):
  "LOOM-8 FM-1" (plugin/EditorPort's table).
- **The managers' SysEx** (core_loom.c's header): the screen reader, the log readout, the app's own frames
  (`app_sysex`: samples.c's 7D 46 4C INFO, PING and the user sample bank, tools/loom_samples.py and its samples
  page), the M-UPGRADE identity, and fm1-base's backup and restore (backup.c: 0x42 streamed, 0x41 pulled, then
  RESTORE FROM USB? SEL / HOME), on a coroutine (the restore waits as on the device). `sysex_test_loom` uploads a
  sample as loom_samples.py does, backs up, restores (HOME, then SEL) and checks both after a reboot.
- **The user sample bank** is raw flash in three windows (0xC1000.., 0xE5000.., 0x93000..), read in place from the
  NOR image (`plat_data`), so it is kept with the plugin's state.
- **flash_sync** is ui.c's autosave without its waits: stopped, not recording, nothing asked, into the project's slot;
  AUTOSAVE off or a project with no slot: only SAVE writes.
- **Licence: un-gated (the owner's call, 2026-10-21).** The code is GPL-3.0-only on MPL-2.0 fm1-base / felucca-bsp;
  Braids, PSXVerb and NuSaw are MIT (LICENSING.md, carried whole in the credits with the OFL texts of its fonts); the
  four factory breaks are free loops by u/FCTRYBEATS with their written permission; the recorded instruments are VSCO 2
  CE (CC0). The factory 909 kit is rendered from 9W9 (GPL-3.0), its hi-hat (`app/samples/909_hat.wav`) from 9W9's hat
  samples (ER-99), the question that gated LOOM-8 with X0X. The owner decided to ship it unchanged: "ship the original,
  it is from the emulated 909 on the schwung firmware for Ableton Move that Charles Vestal made"; the credits name
  that origin. X0X stays gated (its own question, CORES-PLAN.md 6).

### LOOM-8 0.14: more output channels

0.14 moved LOOM-8 to fm1-base 317cb86 (the 0.6.1 notes above are otherwise still how the glue works):

- **More output channels (aout1).** fm1.toml `usb_audio_channels = 10` (`FM1B_UAC_CH`, read from fm1.toml by
  `core_loom.cmake`): the tracks T1..T8 on channels 3..10, beside the master. On the device they go to a computer over
  USB; here `plat_usb_ch` is `plat_glue.h`'s (each rendered block's channels queued beside the master's) and the core
  exports `fm1core_audio_out_info` / `fm1core_audio_out` (fm1core.h); the .rfm1 exports `rfm1_audio_out_info` /
  `rfm1_audio_out` (`fm1_add_rfm1 AUDIO_OUT 10`). No host taking them: `plat_usb_ch` is NULL and LOOM-8 skips the work.
- **The second core** is fm1-base's now (fm1.toml `cpu2`, `plat_cpu2_*`, `plat_core`): `loom_plat.c` runs each job at
  once, as fm1-base's host simulator does. `plat_fm1.c`'s `plat_core` and `plat_usb_ch` are renamed away on include.
- **The factory set** stays built in (`loom_sample.c`, as 0.6.1 had it and the simulator still has it): since 0.8 the
  FM-1's image leaves it to the installer, and a fresh flash here has no bank.
- **The resource region** (fm1.toml `resources`: the 909 cymbals, ER-99's samples, GPL-3.0, and the large type) is
  built in, as the host simulator and the browser emulator have it (`plat_res` over build.py's `fm1_res_data.h`); on
  the device the installer writes it to the flash. The owner's call (2026-11-06): build them in.
- `plat_fm1.c`'s SysEx stream (`plat_sysex_begin` / `put` / `end`) writes into the managers' out ring
  (`fm1core_pl_sxo`, the same USB-MIDI packets as usb.c's).

## Mutable Dreams

Mutable Dreams (Kid Bunka / Christoph Link: six synth tracks or a Lo-Fi kit on Plaits, Rings and Elements models,
Biomes, granular effects, User Banks) is pinned at v1.4 (2026-10-31). fm1-base and felucca-bsp are copies inside the
repository, not submodules. `core_mutabledreams.c` follows `core_loom.c` (fm1.toml `backup = true`, the same newer
fm1-base: plat_fm1.c's host reads need chip/ota.c before it), with the platform's screens in `FONT_S`
(`draw_text_box`, no `sys_text.c` in this fm1-base).

- **The engine is C++** (fm1.toml `o2`: `app/dsp/dreams.cpp` and twelve Mutable Instruments units). They are
  `EXTRA_SOURCES` straight from the submodule, as KARMA's are, with build.py's and `tools/build_local.py`'s flags:
  `-std=c++11 -fno-exceptions -fno-rtti -fno-threadsafe-statics -DTEST`, `app/compat` first (its freestanding
  `<cmath>`, `<algorithm>`, `<new>`: no C++ library in the module), and `PLAT_HOST`, as fm1-base's host and browser
  builds give the o2 units (dreams.cpp's `.pool` section off).
- **The managers' SysEx:** sysex_dispatch.h's order: the screen reader, the log readout, the app's own (`app_sysex`,
  7D 4D 44: the diagnostics and the live editor's transfer), then, only for a frame none of them took, ota_service and
  usb_cmd (backup 0x42, restore 0x41 with RESTORE FROM USB? SEL / HOME).
- **Saving:** only SAVE (the Biome and the prefs) and the bank page (User Banks) write; `flash_sync` has nothing pending.
- **Not built:** the overload hook (`APP_OVERLOAD`: no audio timing on the host, the ECO step never fires), the splash
  and the boot chime's screen (the plat glue skips the splash; the chime plays), the update itself, Bluetooth / WiFi
  (fm1.toml has neither), USB audio in.
- Version and identity: build.py --release 1.4.0's, "1.4.0" and FM-1_710010400 (DEVICE-TEST-REPORT-1.4.txt).
- Licence texts in the .rfm1: its LICENSE (GPL-3.0), LICENSING-GPL.txt, LICENSE-MIT.txt, Mutable Instruments' MIT
  notice (`mutabledreams_mi_mit.txt`: the files' own header, gathered), fm1-base's and felucca-bsp's MPL-2.0 with
  LICENSING.md / NOTICE, the Barlow and Nunito OFL. `presets/` (JSON catalogs) is already compiled into
  `app/dsp/preset_bank.inc` upstream; nothing of it is shipped as a file.

## RemoteFM1

RemoteFM1 (Quixotic7) is the firmware that makes an FM-1 the panel of a host running .rfm1 files; here it is an
.rfm1 itself. Without a host, 0.3.x is an instrument of its own, and that is what the core runs: a DX7 (saadet's FM6,
`firmware/sa/sa_synth.c`, its own unit with `PLAT_HOST` as build.py gives the o2 units), Yamaha's eight ROM
cartridges and the user cartridges, the MIDI controller and its REMOTE mode, 16 loops, the arp, the scales and the
screens.

- **fm1-base and felucca-bsp patched, as build.sh does.** `core_remotefm1.cmake` copies `base/` (include, device,
  lib, host, ble, tools, bsp/chip, bsp/boards) into the build folder and applies `firmware/patches/fm1-base/*.patch`
  and `firmware/patches/felucca-bsp/*.patch` with `git apply` (exactly, or the configure stops). The unit reads
  fm1-base from there. The copy is made again when a patch or a pin changes; the submodule is never touched.
- **Two files through a clang VFS overlay:** `src/rfm_dev.c` (the port on the FM-1: usb.c's rings, the vendor bulk
  pair, the panel's DMA) is `remotefm1_port.c`, and `src/rfm_main.c` is the submodule's file with `rf_run` taking one
  turn a pass (it spins on the tick counter for 2 ms otherwise, and simulated time does not move inside a pass).
- **The port:** the host's MIDI is the USB port. USB SysEx in goes byte by byte to `rf_sx_tap`, as usb.c hands it, so
  a DX7 32-voice dump sent to the core becomes a user cartridge (rfm1_run `--sysex rom2a.syx`: bank 9, USER), and
  RemoteFM1's own F0 7D 52 46 messages reach its parser. SysEx out goes to the USB out ring. Nothing is ever full or
  waited for. No vendor bulk pair, no Bluetooth (`radio_none.c`), one core (`FM1B_CPU2` 0), no managers' SysEx.
- **LEDs:** `plat_lights_levels` (patch 0007, felucca-bsp's `fm1_led_lv`) shows as the mid plane.
- **The ROM voices:** `gen_dx7_rom.py --dir FM1_DX7_ROM_DIR` (a cache path, default `$ENV{DX7_ROM_DIR}`) writes
  `firmware/build/gen/dx7_rom.h` in the submodule's ignored build folder. Without the eight `.syx` files the configure
  fails when the build selects cores (`FM1_ONLY_CORES`) or makes `.rfm1` files; a native build of every core leaves
  RemoteFM1 out with a warning. `core_remotefm1.c` does not compile against a header without the eight cartridges,
  so an INIT VOICE-only build is never made. The `.syx` files and the header are never committed here.
- Version and identity: build.py --release 0.3.1's, "0.3.1" and FM-1_52000301. Not gated.

## VESPER

VESPER (Fat Cat Studios: an ambient worship synth, 16 scenes of four LUSH voices around a major key, a global effects
chain) is pinned at vesper-2.0.1 (f50977b). Its fm1-base (d8ff8f4) is newer than Mutable Dreams'; `core_vesper.c`
follows `core_mutabledreams.c` without backup.c (fm1.toml has no `backup`), with `sys_text.c` (this fm1-base's
platform screens) and two stand-ins: usb.c's `midi_usb_lost` (0: the link never drops) and lcd.c's `lcd_cmd` /
`lcd_data` (app.c's panel_tune, the ST7789 gamma at the splash, which is not run here).

- **VESPER's code is fm1.toml's `o2` units** (app/vesper/: port.c, the screens, the scenes, LUSH, the open FM1 engine,
  the third-party DSP), `EXTRA_SOURCES` straight from the submodule with build.py's o2 flags: its `o2_cflags`
  (`FM1_HOST_TEST`, `FM1_OPEN_WEB`, `VESPER_FMB`, `-fwrapv`), `-include vesper/prefix.h` (VESPER's own heap), its
  include list in its order (two `engine.h`: web/engine's first), and `PLAT_HOST`, as its host simulator and browser
  build compile them. The device-only parts stay out: the IR pass (`mul64_outline.py`, a CPU erratum), `vesper/libc`
  (`device_include`), the `.pool` section. The proprietary SDK library (`libfm1_engine.a`) is not in the repository and
  nothing links it.
- **The managers' SysEx:** main_fm1.c's order: the screen reader, the log readout, the remote control (this fm1-base's,
  no lease: op 5 is taken unanswered), the app's own (`app_sysex`: VESPER's project transfers F0 7D 'F' 'M' 02, MMC, a
  DX7 single voice; transfer.c answers INFO, cmd 0), then `ota_service`. The accept filter sees four bytes of a frame
  (`FM1SX_PREFIX`): VESPER's frames are taken by their first four, `vesper_sysex` checks the rest.
- **Saving:** VESPER keeps its projects, settings, DX7 banks and session in the data area itself (vesper/port.c maps
  its 1.x flash partition to 0x97000..; the sample bank is its built-in WORSHIP bank, read only); the store holds only
  the panel calibration. `flash_sync` has nothing pending.
- **RUN_ARGS:** VESPER loads scene 1 four seconds after power-on (screen.c, unless input came first) and the scene plays
  from PLAY: PLAY at 5 s, the chord at 6 s.
- Version and identity: build.py --release 2.0.1's with tools/identity.patch (fm1.toml `id_digits = 3`): "2.0.1" and
  FM-1_8837201. USB product (fm1.toml `usb_product`): "VESPER FM-1".
- Licence texts in the .rfm1: LICENSE.md (GPL-3.0 with the linking exception), THIRD_PARTY.md (Open303, DaisySP,
  stmlib, emu2149, SEA: MIT; MSFA / Dexed and M-VAVE's V15 factory DX7 voice: Apache-2.0), SAMPLE-CREDITS.md (VSCO-2
  CE, CC0), fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL. Not gated.

## Berlinan

Berlinan (Jiří Píša: a generative Berlin School MIDI sequencer, the C translation of Berlinan for macOS) is pinned at
v0.5.1 (afe2d93). Its fm1-base and felucca-bsp are AMB-1 1.3's (15dff6d, 6b087c2), so `core_berlinan.c` follows
`core_amb.c`.

- **It makes no sound.** `app_render` writes silence; the sequencer (app/runtime.c, from the 1 kHz `app_tick` and
  `app_loop`) sends its notes, CC, the MIDI clock, Start and Stop through `plat_midi_out` to the USB-MIDI out ring, and
  follows an incoming clock (EXT) from the host's MIDI in. rfm1_run's chord RMS is therefore 0: `RUN_ARGS --press
  PLAY@2000 --min-rms 0`, and `--midi-out` shows the Demo trio playing on channels 1-3.
- **The engine** (fm1.toml `o2`: app/engine/*.c and Berkeley SoftFloat 3e, app/engine/softfloat/*.c) is
  `EXTRA_SOURCES` straight from the submodule, with build.py's host flags (`-std=c99 -w -DPLAT_HOST`, each file's own
  directory, app/engine).
- **One file read from the glue:** app.c includes `app/libc/libc.c` (the device's memmove, strcmp, abs and 64-bit
  divides for the freestanding toolchain) when `PLAT_HOST` is off; a clang VFS overlay reads `berlinan_nolibc.c`
  (empty) in its place.
- **The managers' SysEx:** main_fm1.c's order: the screen reader, the log readout, the remote control (no lease in
  this fm1-base); no `app_sysex`; then ota_service (the M-UPGRADE identity) for a frame none of them took.
- **Saving:** only SAVE writes (pressed while playing, at the stop); `flash_sync` waits while a SAVE is pending.
- Version and identity: build.py --release 0.5.1's, "0.5.1" and FM-1_23000501. USB product (fm1.toml
  `usb_product`): "FM-Berlinan". Not gated: GPL-2.0-or-later; SoftFloat BSD-3-Clause; the Barlow OFL.

## MODELAR

MODELAR (Hirakos: a semi-modular drone synth played like a Kaoss Pad, four cross-modulating oscillators, the keys an XY
pad and gestures, a stereo FX chain, ARP and SEQ) is pinned at v0.3 (89475ca). Its fm1-base (865bc2f) is between
LOOM-8's and VESPER's; `core_modelar.c` follows `core_vesper.c` (branch rfm1-vesper) with `sys_text.c`, without
backup.c and without app_sysex (MODELAR has neither); neither of VESPER's two stand-ins is needed here.

- **The sound is fm1.toml's `o2` unit** (`app/dsp/synth.c`), `EXTRA_SOURCES` straight from the submodule with
  `PLAT_HOST` (its `.pool` section off), as build.py's host and browser builds compile it.
- **The managers' SysEx:** main_fm1.c's order: the screen reader, the log readout, the remote control (this fm1-base's,
  no lease), then `ota_service` (the M-UPGRADE identity). No app frames.
- **Saving:** SAVE writes the patch and its eight patterns into the slot (store.c: 16 slots and a quick backup, 12 KiB
  each from 0x97000 in the data area, `plat_data_write`); the system settings are a store object (0xFC000) written as
  they change; `flash_sync` has nothing pending.
- **RUN_ARGS:** MODELAR starts with its four volumes at 0 (silent until K1..K4 are turned), so the run turns them up
  through the remote control: `tests/fixtures/modelar/volumes.syx` (F0 7D 4C 43 03 role 104 F7 for K1..K4, three
  times), sent as `--sysex`.
- Version and identity: build.py --release 0.3's, "0.3" and FM-1_42000300. USB product (fm1.toml `usb_product`):
  "MODELAR FM-1". Not built: the splash (the logo), USB audio in.
- Licence texts in the .rfm1: MODELAR's LICENSE (MPL-2.0), fm1-base's and felucca-bsp's MPL-2.0 with their notes, the
  Barlow OFL. Not gated.

## CTL-1

CTL-1 (Charles Vestal: a MIDI controller for the FM-1, the keys with velocity and aftertouch in any scale with its
chords under the black keys, the knobs as controllers in four banks, an arpeggiator and a four-track Euclidean drum
sequencer, with an onboard General MIDI synth) is pinned at v1.0.1 (2b560cf). Its fm1-base (698e2cb) is AMB-1 1.3.1's
(9bca715) with one installer-page fix; `core_ctl1.c` follows `core_amb.c`, with lib/touch.c (`APP_TOUCH`: the velocity and pressure path
above), lib/btdev.c (`APP_BTDEV`: the Setup page's Bluetooth devices, never any here) and the remote control.

- **The USB build** (build.py `--no-ble`, `ctl-usb.fwsc`): `FM1B_BLE` 0 (plat.h's default), `radio_none.c`; the Setup
  page shows no Bluetooth page, as on that release file.
- **It has sound of its own.** Its MIDI (the keys, the knobs, the arpeggiator, the sequencer, the MIDI clock) goes out
  through `plat_midi_send` to the USB-MIDI out ring, and the onboard GM synth (Sonivox EAS, Sound on by default) plays
  it too: rfm1_run's chord is audible, no RUN_ARGS; `--midi-out` shows the clock (F8) and the chord's notes.
- **The GM synth** (fm1.toml `o2`: app/dsp/gm.c and app/dsp/eas/*.c, its 200 KB sound set) is `EXTRA_SOURCES` straight
  from the submodule with build.py's host flags (`-std=c99 -w -DPLAT_HOST`, dsp and dsp/eas, each file's own
  directory). The device-only `<string.h>` (`device_include` dsp/eas/fm1inc) stays out.
- **The managers' SysEx:** main_fm1.c's order: the screen reader (the FM-1 Screen Reader, which CTL-1's README names:
  HELLO answers "CTL-1 1.0.1" and its words link), the log readout, the remote control (no lease in this fm1-base); no
  `app_sysex`; then `ota_service` (the M-UPGRADE identity, for the installer page web/ctl_installer.html) every pass.
- **Saving:** ui.c's autosave writes the settings (store object 0xFC000) a few seconds after a change; `flash_sync` is
  that save without its waits, deferred while the transport plays.
- **Not built:** the splash (`APP_SPLASH`), `APP_QUIET` (no radio), `APP_OVERLOAD` (no audio timing on the host),
  Bluetooth MIDI and its devices, USB audio.
- Version and identity: build.py --release 1.0.1's, "1.0.1" and FM-1_6010001 (fm1.toml `id_prefix` FM-1_6 + 01 00 01).
  USB product (fm1.toml `usb_product`): "CTL-1 FM-1".
- Licence texts in the .rfm1: its LICENSE (MPL-2.0) and LICENSING.md, Sonivox EAS's Apache-2.0 and NOTICE, fm1-base's
  and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL. JieLi's Bluetooth libraries are not in the repository
  and not in this build. Not gated.

## ECHOFIELD

ECHOFIELD FM-1 (Philip Bos: a granular sampler, six cloud modes over a 16-slot IMA ADPCM sample bank in the flash, 14
CC0 factory sounds, presets, a filter / delay / reverb / tape chain, and a companion web app for samples, presets and
recording) is pinned at v0.2.8 (8187473). Its fm1-base (4039a8b, 2026-10-31) is the newest here; `core_echofield.c`
follows `core_frasil.c` (backup.c, the service's coroutine, lib/touch.c's host part for `APP_TOUCH`), with
`sys_text.c` and VESPER's `midi_usb_lost` stand-in.

- **app.c as the browser emulator compiles it** (build.py `--web`: `PLAT_HOST` with emcc). Two things in app.c depend
  on it: an empty bank gets the 14 factory sounds at power-on (`emu_factory`, under `__EMSCRIPTEN__`: "an emulated FM-1
  starts as a real one does after the flasher"; the sounds are the fm1.toml gen step's `factory_data.h`, from
  companion/factory), and `settle()`, which on the device spins on `plat_ms` while the audio interrupt fades the output
  around a flash write, returns at once (simulated time does not move inside a pass). A native build defines
  `__EMSCRIPTEN__` around the include for the same path. The host simulator's hooks (`app_host_cmd`, `app_expect`) are
  compiled, unused.
- **The engine** (fm1.toml `o2`: app/dsp/engine.c) is its own unit (`echofield_dsp_engine.c`, `PLAT_HOST`: its
  `.ram_text` off).
- **The sample bank** (bank.c: 92 sectors of 4 KiB in the data windows) is raw flash on the NOR image, kept with the
  plugin's state, the factory sounds included.
- **The managers' SysEx:** main_fm1.c's order: the screen reader ("ECHOFIELD 0.2.8"), the log readout, the remote
  control (no lease); no `app_sysex`; then `ota_service` (the M-UPGRADE identity) and usb_cmd: backup (0x42 "ECB1"),
  restore (0x41, SEL / HOME), then the companion's commands (`APP_USB_CMD`, proto.c: HELLO, DIR, UPLOAD with its read
  requests, ERASE, RENAME, PARAMS, SET, PRESETS, PRESET OP, READ, WIPE, PRESET GET / PUT, STATS; the 0x7F notices
  out), on the coroutine (an upload and a restore wait for the host). `sysex_test_echofield` runs the companion's
  connect (HELLO), DIR, PRESETS, PARAMS, an export (READ, checked against factory.json's CRC), an upload, SET, a
  backup, the update keys and a reboot from the flash image.
- **Saving:** settings, presets and the bank are written when they change; `flash_sync` is app_frame's session save
  without its waits (deferred while something sounds).
- **Not built:** the splash, the overload hook (`APP_OVERLOAD`), the second core (fm1.toml `cpu2`: one core renders
  every grain; `plat_cpu2_*` say "off, never given up"), the screen mirror (fm1.toml `mirror`: the companion's Mirror
  gets no answer), USB audio (`usb_audio_in`: the computer recording the FM-1's output, the companion's takes; the
  core's output is the host's audio).
- Version and identity: CHANGELOG.md's first `## X.Y.Z` (VERSION_FILE), build.py --release's: "0.2.8" and
  FM-1_3246000208 (fm1.toml `id_prefix` FM-1_3246 + 00 02 08). USB product: "ECHOFIELD FM-1".
- Licence texts in the .rfm1: its LICENSE (MIT) and LICENSING.md, the factory sounds' CC0 note
  (`echofield_factory_cc0.txt`), fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL. Not gated.

## Mighty Arp

Mighty Arp (Nick Culbertson / Moby Pixel: a 4-op FM and subtractive synth around a chance arpeggiator, 50 sounds and
RANDOM, a 32-step sequencer, chords, effects) is pinned at v1.5 (1283d87). Its fm1-base (b0976f2) is CTL-1's and
AMB-1's 3ae2a65 plus usb_audio_channels (`plat_usb_ch`, plat_fm1.c's "no computer recording" here); `core_mightyarp.c`
follows `core_ctl1.c` (lib/touch.c for `APP_TOUCH`, sys_text.c, ota.c before plat_fm1.c, the `midi_usb_lost` and
`fm1_guard_pc_extend` stand-ins, the four-argument mirror), without btdev.c and without `app_tick` (no `APP_TICK`).

- **The engine** (fm1.toml `o2`: app/dsp/engine.c) is its own unit (`mightyarp_dsp_engine.c`, `PLAT_HOST`).
- **Not built:** Bluetooth MIDI (fm1.toml `ble`, `ble_stack = "own"`: `radio_none.c`, GLOBAL's BLUETOOTH switches
  nothing), the second core (fm1.toml `cpu2`: `plat_cpu2_set` says -1, one core renders every voice, as on a unit
  whose second core was given up), the splash, the overload hook, USB audio.
- **The managers' SysEx:** main_fm1.c's order: the screen reader, the log readout, the remote control (no lease), then
  `ota_service` (the M-UPGRADE identity). No app frames, no backup.
- **Saving:** only SAVE writes (the settings; on SOUNDS a user sound); `flash_sync` has nothing pending.
- Version and identity: build.sh --release 1.5's (tools/xxyy.py over build.py: X.Y only, 8 digits): "1.5" and
  FM-1_62790105 (fm1.toml `id_prefix` FM-1_6279 + 01 05). USB product: "Mighty Arp FM-1".
- Licence texts in the .rfm1: its LICENSE (MPL-2.0) and LICENSING.md, fm1-base's MPL-2.0, LICENSING.md and CREDITS.md,
  felucca-bsp's MPL-2.0, LICENSING.md and NOTICE, the Barlow OFL (the only font gen_font.py builds). Not gated.

## HADAL-1

HADAL-1 (Polystellarflow: generative dark ambient, drones, choirs, bells and 135 sound effects that change by themselves
across 15 worlds, with melting pictures) is pinned at v1.0.1 (7909c72). Its fm1-base (vendored under `base/`) is the
nearest to VESPER's of the family (plat_fm1.c adds `plat_data_read`, `plat_usb_play_gain`, `plat_store_room`,
`plat_code_window`); `core_hadal1.c` follows `core_vesper.c` without backup.c (fm1.toml has no `backup`), with
`sys_text.c`, VESPER's `midi_usb_lost` stand-in and the guard's `fm1_guard_pc_extend` (nothing to extend).

- **The engine and the pictures** are fm1.toml's `o2` units (app/dsp/hadal.c, vis.c), `EXTRA_SOURCES` straight from
  the submodule with `PLAT_HOST` (their `.pool` section off).
- **The second core** (fm1.toml `cpu2`): `plat_cpu2_*` are fm1-base's host simulator's, in the core: each job runs at
  once, in order, so hadal.c's split render gives a two-core unit's sums; the SYSTEM page says 2 CORES.
- **The render** is main_fm1.c's without USB audio: `app_render` at MASTER's gain, then `app_after_tap` (uac_mix.h:
  the app's speaker tuning).
- **The managers' SysEx:** main_fm1.c's order: the screen reader, the log readout, the remote control; no `app_sysex`;
  then `ota_service` (the M-UPGRADE identity).
- **Saving:** SAVE's slot and project (store objects) and the GLOBAL notebook (two data-area pages, `plat_data_*`)
  are written after a fade (`save_when_quiet`); `flash_sync` writes what is pending without the fade.
- **Not built:** the splash, the overload hook's effect (no audio timing on the host), USB audio in (fm1.toml
  `usb_audio_in`: the FM-1 recorded by a computer as an audio interface, with its SYSTEM page's USB settings: full
  level, the split recording, the recording's tone; the core's output is the host's audio). app.c restores the
  picture's saved brightness (GLOBAL BRIGHT) at power-on in that USB-audio block too, so here, as in HADAL-1's own host
  and browser builds, a saved BRIGHT applies when it is changed, not at power-on.
- Version and identity: build.py --release 1.0.1's, "1.0.1" and FM-1_96010001 (fm1.toml `id_prefix` FM-1_96 + 01 00
  01). Licence texts in the .rfm1: its LICENSE (MPL-2.0), fm1-base's and felucca-bsp's MPL-2.0 with their notes and
  fm1-base's CREDITS.md, the Barlow OFL. Not gated.

## MORSE

MORSE (Da-Wei Lee: a pocket Morse code machine, a keyer and decoder on the keys, rhythm drills, flash cards in Koch
order, listening practice, typing on the keys, Vail-format MIDI keying) is pinned at v0.6 (60f76cf). The app is the
repository's root (app.h, app.c, fm1.toml) with fm1-base in `fm1-base/`, not `app/` and `base/`: the includes, the
generate step (run in the root, `fm1-base/tools` on the path) and the licence paths say so. Its fm1-base is SY1's
(c8e0599); `core_morse.c` follows `core_sy1.c` without the second core and without lib/touch.c, with `app_tick`
(APP_TICK, `in_tick` around it as main_fm1.c) and the app's own SysEx.

- **No o2 units:** the sidetone (tone.c) is in app.c's unit.
- **The managers' SysEx:** main_fm1.c's order: the screen reader, the log readout, the remote control, the app's own
  (`app_sysex`: the host link F0 7D 4D 4F, host/morse and the progress page), then `ota_service`.
- **Saving:** one record (settings and the cards' progress, store object at 0xDA000) 3 s after a change;
  `flash_sync` writes it without the wait.
- **RUN_ARGS:** MORSE starts on PRACTICE, where the keys are silent until a card asks: `--press PLAY@1000` starts the
  practice and the card's prompt sounds.
- **Not built:** Bluetooth MIDI (fm1.toml `ble`, `ble_stack = "own"`: `radio_none.c`; SETTINGS > BLUETOOTH says NOT
  IN THIS BUILD, app.c's own text for a build without it), the splash.
- Version and identity: build.py --release 0.6's, "0.6" and FM-1_41000600 (fm1.toml `id_prefix` FM-1_41 + 00 06 00).
  USB product: "MORSE FM-1".
- Licence texts in the .rfm1: its LICENSE (GPL-3.0), fm1-base's MPL-2.0, LICENSING.md and CREDITS.md, felucca-bsp's
  MPL-2.0, LICENSING.md and NOTICE, the Barlow OFL. common/ (hostlink, ledfx) is MIT by SPDX header only (no MIT text
  in the repository). Not gated.

## Golf

Golf (BARNIR: a wavetable synthesizer, two oscillators morphing through 130 built-in tables with unison and warps, a
ladder filter, two LFOs and a modulation matrix, a 32-step sequencer inside the engine, an arpeggiator, effects) is
pinned at v1.0 (8396679). The app is `eigen/`. **The repository has no fm1-base:** `eigen/bouw.sh` copies the app into
any `$FM1_BASE` checkout. The glue pins one beside it, `cores/golf-fm1-base` = fm1-base @ 68fdaf8 (its main at Golf
1.0's tag, 2026-11-14: SY1's c8e0599 plus uac_mix.h's MASTER slide), unmodified; `core_golf.cmake` stops at configure
when it is not checked out, and an update of Golf's pin leaves this one as it is. `core_golf.c` follows `core_sy1.c`
(the second core simulated, lib/touch.c for `APP_TOUCH`).

- **The engine** (fm1.toml `o2`: eigen/dsp/gf_engine.c) is its own unit with `PLAT_HOST`. Its voice code asks for the
  device's `.app_ram` section on every compiler but the Mac's, Linux's and Windows' (`GF_HOT`): `-Dsection(x)=aligned(4)`
  on that unit (emcc).
- **The render** is main_fm1.c's with USB AUDIO full (app.c asks `plat_usb_audio_full(1)`): the render at 4096, then
  MASTER after it (uac_mix.h, its slide across the block); no USB audio in or out.
- **The managers' SysEx:** main_fm1.c's order: the screen reader, the log readout, the remote control; no `app_sysex`;
  then `ota_service` and usb_cmd: the app's (`APP_USB_CMD`, 0x61: tools/golf_tabellen.py's wavetable bank, pulled
  from the host with ota.c's read requests) on the service's coroutine (`FM1CORE_PL_SX_CORO`). No backup, no mirror
  (fm1.toml `mirror`: not built).
- **Saving:** only SAVE writes (a user preset and the pattern, store objects); the bank's upload writes the data area
  at once; `flash_sync` has nothing pending.
- **Not built:** the splash (`APP_SPLASH`), the overload hook (`APP_OVERLOAD`: no audio timing on the host; the voices'
  unison cap never drops), the screen mirror, USB audio.
- Version and identity: build.py --release 1.0's, "1.0" and FM-1_28010000 (LEARNINGS.md). USB product: "Golf FM-1".
- **Licence.** LICENSE, README and fm1.toml say MPL-2.0; the source files' headers say "Copyright (C) 2026 BARNIR. Alle
  rechten voorbehouden." (all rights reserved), a question for the owner. The wavetables are, by TABELLEN.md, Golf's
  own and resyntheses of CC0, The Unlicense, CC BY (credits in TABELLEN.md), MIT (Mutable Instruments Tides / Plaits,
  4ms SWN) and GPL-3.0 (Surge XT) sources; TABELLEN.md puts the GPL-3.0 text and MIT notices in a `licences/` folder the
  repository does not have, so the .rfm1 carries `golf_third_party.txt` (the MIT notices, gathered from TABELLEN.md's
  credits) and FM1VST's own GPL-3.0 text. Also in the .rfm1: Golf's LICENSE, TABELLEN.md, fm1-base's MPL-2.0,
  LICENSING.md and CREDITS.md, felucca-bsp's MPL-2.0, LICENSING.md and NOTICE, the Barlow OFL. 96 presets are
  converted from BARNIR's own Golf plug-in. Not gated.

## A next fm1-base app

A `core_<app>.c` like `core_amb.c` (the app's hooks: its `sync` reads its own UI state), a descriptor, a cmake with
the app's GEN_ROOT, a conformance script and a golden script. BLE / WiFi apps would need the radio stand-ins of
`base/host/plat_host.c` instead of `radio_none.c`.
