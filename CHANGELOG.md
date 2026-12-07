# Changelog

FM1VST's releases. The version is `project(FM1VST VERSION ..)` in CMakeLists.txt (the plugin shows it in its
settings sheet); a release is the tag `v<version>` on it (.github/workflows/release.yml builds and publishes it).

## Unreleased

- **Emulated firmwares on x86-64 are back to 1.6x real time** (issue #12). The bump to fm1-emu badaa01 replaced
  FM1VST's own x86-64 JIT with upstream's, which ran Felucca 1.8.4 at 1.4x on an Intel Xeon W-2275. A new patch 0005
  gives upstream's x86-64 code native versions of five hot instructions it sent to the interpreter (unary ops, divide,
  register-pair loads and stores, `cli` / `sti`, byte reversal): Felucca 1.6x, SLOOP 1.3x, X0X 1.1x, WaveGraph 1.1x.
  The emulated machine's state is the same as on upstream's JIT, checked at every 100 ms over 10 s on all four.

## 0.8.0 (2026-12-02): Windows, and Fantasy CFWs in the plugin

### FM1VST on Windows

FM1VST builds and runs on Windows 10 / 11 (x64): the **VST3** (installed per user to
`%LOCALAPPDATA%\Programs\Common\VST3\FM1VST.vst3`, which hosts scan like `Common Files\VST3`) and the **Standalone**
(`FM1VST.exe` with its `cores\` beside it). Build it with `tools\win\configure.ps1` and `tools\win\build.ps1` (the
README's "Windows" section): Visual Studio 2022 (the Build Tools are enough) and LLVM's clang-cl, Ninja.

- **The cores** are DLLs (`*.fm1core`) built by clang-cl from the firmwares' unmodified GNU C (the glues' GCC flags
  go to the clang driver; `-std=gnu11` as on macOS). Each instance loads its own copy
  (`%LOCALAPPDATA%\fm1emu\instances\<uuid>\`), as on macOS; the user folder is `%APPDATA%\fm1emu\cores\`.
- **The coroutine** (the Dinghy family's main loop, Melodee, Tonitor ..) is a Win32 fiber on Windows
  (core-glue/common/coro.c).
- **Remote FM-1** over WinMM (plugin/RemoteMidiWin.c, RemoteFM1's host glue unmodified on a small pthread shim):
  discovery follows the macOS rule, the unit's USB IDs (1209:0001) read from the device tree (a port's PnP interface,
  then its parents; a stock FM-1 is never touched; ports without USB IDs by their "FM-1" name), frames over SysEx (no
  libusb bulk yet). Tried with a unit on RemoteFM1 (USB, Windows 11's MIDI Services): found by HELLO, 479 frames in
  30 s all acknowledged (mean 26 ms, max 31), no decode errors, the session ended cleanly; the unit's panel came back:
  the encoders (detents) and MASTER (its 0..1023 sweep) as events; no key or button messages were seen in two
  runs (WinMM showed none at all: not confirmed either way). `tools/remote_probe` (`cmake --build .. --target remote_probe`) runs that check
  against a unit without the plugin; `FM1VST_REMOTE_DEBUG=1` prints each port's USB IDs and whether it is a candidate, and every short
  message the unit sends.
- **Emulated firmwares** (the fm1emu core, Rust: rustup's MSVC toolchain) build and run on Windows: Felucca 1.8.4
  from the Hub passes the core's conformance (boot, screen, sound, the flash round trip, a double load).
- **fm1-emu gets an x86-64 JIT** (core-glue/fm1emu/patches/0005, for Windows, Linux and macOS on x86-64): Felucca
  1.8.4 at 360 MHz now runs at 1.6x real time on an Intel Xeon W-2275, where fm1-emu's interpreter ran at 0.3x
  (upstream's JIT is AArch64 macOS only). It is checked against the interpreter (fm1-core's random-block tests and
  `jit_check`: the same machine state every 10 ms); `FM1EMU_JIT=0` turns it off.
- **Copy screen** puts the image on the Windows clipboard (CF_DIB and PNG; tests use private in-process stores,
  never the system clipboard). **Video recording** stays macOS only (AVFoundation): elsewhere the Standalone offers
  none of it. **Show to editors** needs virtual MIDI ports, which Windows does not have.
- **The firmwares' host code** builds unmodified: `core-glue/common/win` supplies what it includes from POSIX and
  macOS (pthread, unistd, os_unfair_lock, clock_gettime), without `windows.h`. `exit.h` includes UCRT's `process.h`
  first: its `noreturn` declaration of `exit` must never meet the redirect macro (the code after a firmware's
  `exit()` was dropped: a halt ended the whole process). The generators run with `PYTHONUTF8=1`.
- Verified on Windows (`ctest`: 41 passed, `remote_test` and `ui_render_test` included): ChoralRoot, CoralFlower, PurpleMonkey, Felucca, Melodee, GR!MM and
  Elasticat pass their smoke, conformance and SysEx tests, the parameter maps theirs; `plugin_test`, `knob_test`,
  `panel_render_test`, `double_load_test` and `halt_test` pass. The build needs Python 3.11+ and Pillow's raqm
  (fribidi) for the font generators (README). `-DFM1_SKIP_CORES=<names>` leaves single cores out;
  `-DFM1_GOLDEN_CHECKS` (off on Windows) builds the golden checks' POSIX host sims; `rfm1_ep_choralroot` (it forks)
  is not run on Windows.

### .rfm1 firmwares in the plugin

The plugin runs `.rfm1` firmwares ([docs/RFM1-FORMAT.md](docs/RFM1-FORMAT.md)), the format the RemoteFM1 apps run,
on a third engine beside Native and Emulated: **the .rfm1 engine** (`core-glue/rfm1`, `rfm1.fm1core`: the cart in
wasm3 v0.5.0, behind the core ABI; the panel is the cart's own memory). On macOS and Windows alike.

- **The browser** lists RemoteFM1FW's release (its `SHA256SUMS`, the cards from `catalog/catalog.json`; 152 files
  today) beside the native cores and the Hub, with an RFM1 badge and an ".rfm1" engine filter; a pick downloads the file
  through the Hub's service (the SHA-256 checked, cached), or runs it from the cache at once. **Your own .rfm1** (the
  firmware page's "Open...") is kept in `<fm1emu>/rfm1/user`. A firmware with several engines starts native, else
  .rfm1, else emulated.
- A **Fantasy CFW** cart (Elasticat's `.rfm1`) gets the RemoteFM1 folder and the live input as a native one does.
- The state keeps the cart by id, version and SHA-256 (a project reopened offline finds it in the cache or your
  files) and its flash; the working flash, presets and backups are per cart (`<fm1emu>/rfm1/<id>`).
- wasm3 interprets: on an Intel Xeon W-2275, Felucca's `.rfm1` runs at 13x real time, ChoralRoot's 5.7x, Elasticat's
  4.2x (core-glue/rfm1/README.md). Not served yet: more outputs (aout1), readouts (rd1), ep1, tk1.
- Tests: `core_conformance_rfm1`, `fantasy_test_rfm1`, `rfm1_plugin_test` (your file, the state, a Fantasy cart, the
  catalog and a download, a bad file); the `.rfm1` files they use are machine-local (`build-fm1emu/rfm1/`).

### Fantasy CFWs, native

A Fantasy CFW ([docs/VIRTUAL-CARTS.md](docs/VIRTUAL-CARTS.md)) now runs as a native core in the plugin, with its
shared folder and the live input:

- **The RemoteFM1 folder:** `~/Music/RemoteFM1` on macOS, `Documents\RemoteFM1` on Windows, changeable on the
  firmware page ("RemoteFM1 folder", and "Open" to show it and make a running cart rescan). `audio/` is shared by
  every cart; a cart keeps its own files in `data/<id>/`. core-glue/common/rfm1_host.c serves `rfm1_host.h` natively
  (until now it answered "no folder"): an IO thread per instance, the section 4 contract (asynchronous, the cart's
  buffer written only during its own poll), the sandbox of section 3.
- **The live input (ain1):** the plugin has a stereo input bus (optional: mono or none also load); a Fantasy CFW
  that wants ain1 gets it, resampled to 44.1 kHz, right before each audio block. Other cores ignore it.
- **Fantasy CFWs are marked:** a FANTASY badge on the firmware card, what it uses in its tooltip and in About.
- **Elasticat** (Quixotic7's sample-mangling sequencer) is bundled as a native Fantasy CFW, in the public set
  (`tools/release/cores.tsv`), its submodule pinned at 0.6.101 (stem export: PROJECTS B8 writes the tracks, sends and mix as WAVs to /data/exports).
- The core ABI is unchanged (6): optional module symbols `fm1core_fantasy`, `fm1core_fs_root`, `fm1core_audio_in`,
  `fm1core_audio_in_info` (core-api/fm1core.h); `fm1_add_rfm1(.. VIRTUAL NEEDS .. WANTS .. FOLDERS ..)` gives the
  native core its manifest too.
- Tests: `common_rfm1_host_test` (the file API: sandbox, every operation, cancel, the request limit) and
  `fantasy_test` (native Elasticat finds the test loop in a RemoteFM1 folder, plays it, takes the input).

## 0.7.0 (2026-11-25): build your firmware as an .rfm1

### The .rfm1 toolchain, for firmware authors

FM1VST now builds `.rfm1` files: an FM-1 firmware compiled to WebAssembly to run inside host apps (RemoteFM1 on
iOS, Android, the web and the Ableton Move), with your sources and FM1VST's glue for them. Pin this release
(`ref: v0.7.0`) in your firmware's CI and attach the file to your own releases. The guide is
[docs/RFM1.md](docs/RFM1.md); the format is [docs/RFM1-FORMAT.md](docs/RFM1-FORMAT.md).

- **`fm1_add_rfm1(<id> AUTHORS ..)`**, one line in a core's glue (cmake/FM1Rfm1.cmake). `-DFM1_RFM1_ONLY=ON`
  configures only the cores and their .rfm1 files (no plugin, no JUCE), and `-DFM1_ONLY_CORES=<id>` only yours, so
  only your firmware's submodule has to be checked out. The manifest's id, name, version, licence and source URL come
  from your descriptor; the file carries your licence texts, credits and FM1VST's licence.
- **`tools/rfm1_check.py`** (standard library Python) checks a whole module: manifest, imports, exports and their
  signatures, memory, every instruction. **`rfm1_run`** (wasm3) runs it as an app would: boots it, plays a chord,
  fails if it traps, halts, stays silent or never draws; it saves WAVs and screens, presses buttons, turns knobs. The
  build runs both on every file as ctests (`rfm1_<id>`).
- **Your repository's `RemoteFM1Metadata.json`** (skin and button / knob labels) is packed into the file
  ([docs/RFM1-METADATA.md](docs/RFM1-METADATA.md)).
- Optional host capabilities, used where a host has them (`WANTS`): **`ain1`** audio input, **`aout1`** more output
  channels (LOOM-8's tracks on 3..10), **`cpu2`** core 1 on a host thread, **`rd1`** live knob labels and readouts,
  **`tk1`** the Ableton Move takeover ([docs/RFM1-TAKEOVER.md](docs/RFM1-TAKEOVER.md)), **`ep1`** engine parameters
  ([docs/RFM1-FORMAT-ep1.md](docs/RFM1-FORMAT-ep1.md)); live panel labels ([docs/DYNAMIC-LABELS.md](docs/DYNAMIC-LABELS.md));
  Fantasy CFWs, host-only carts with a shared folder ([docs/VIRTUAL-CARTS.md](docs/VIRTUAL-CARTS.md)).
- A gated core is never built as an .rfm1 unless its glue says `HOSTED_DESPITE_GATE` (hosted at RemoteFM1FW, never
  bundled).

### More firmwares, as .rfm1 files

About 95 more firmwares have glue in FM1VST now, most of them built as .rfm1 files for the RemoteFM1 catalogue (live
labels and readouts, rd1, for most). They are not in the plugin's public build: it bundles the public set in
`tools/release/cores.tsv`, as before, and a public build now leaves out every core not listed there, gated or not.

### The plugin's firmwares

- **ChoralRoot 0.46** (from 0.29.2): every release since, with the Move takeover, the engine picker's readout and
  engine parameters.
- **ChoralRoot's host parameters follow 0.46**: Perform Mode sets the chord's PERF mode again (it was one entry off
  since 0.39's per-part picker), FX Page has the Routing page, and Filter is Off / All / Chord / Bass.
- Updated to their latest stable releases: Felucca 1.8.2, S1Vave 2.0.1, DUELL 1.3.6, FMini-1 2.6.0, Skiff 2.7,
  OberVave 3.5.2, CoralFlower 0.7.1, FiMba-1 0.7.0, FoMni-1 0.5, PurpleMonkey 0.12, AMB-1 1.3.2.
- **S1Vave** joins the public build (2026-10-29).
- **LOOM-8 leaves the public build.** Since 0.14 it builds in the 909 cymbals, the same open question as X0X's; it is
  hosted as an .rfm1 only, as its author ships it (gated 2026-11-06).
- The Remote FM-1 host library from RemoteFM1 0.3.1 (its portable core relicensed to MPL-2.0).

## 0.6.2 (2026-10-27): Remote FM-1 over Bluetooth MIDI

- **Remote FM-1 over Bluetooth MIDI.** A unit on RemoteFM1 0.2 or later, paired with the Mac over Bluetooth (it shows
  as "FM-1 ..."), can be the panel too: the plugin finds it by that name, and other Bluetooth MIDI gear never gets a
  message. The status says *connected (Bluetooth, N fps)*.
- **Frames paced for the unit** (libremotefm1 from RemoteFM1 0.2.2). Over Bluetooth the plugin sends no more than
  the unit's radio carries, so the screen no longer updates in random chunks. Changed tiles go in 4 colours first
  and in their exact colours once the screen has been still for a second.
- **Changes shown whole, about 6x faster with 0.2.2.** With a unit on RemoteFM1 0.2.2, each screen change appears at
  once when all of it has arrived, at about 30 KB/s (0.2.2's faster radio) instead of about 5.5 KB/s for older units.
  Update the unit to 0.2.2 for both.
- **USB first.** A unit connected by USB and Bluetooth at once is driven over USB.
- The settings sheet's Remote FM-1 diagnostics count, over Bluetooth, the tiles sent in 4 colours, those made exact,
  and the frames held for whole changes.

## 0.6.1 (2026-10-23): the big LCD in Device recordings, Show keyboard shortcuts

- **Video recording: the big LCD in Device takes.** With "Big LCD above the panel" on (the sheet's View, or the `
  key), a Device take records that layout: the LCD square above the panel, both drawn from the same moment, so sync
  is as before. The frame is portrait in the layout's shape, 720 × 1162 (720p) or 1080 × 1744 (1080p): about as many
  pixels as the 16:9 sizes, with no bars. The setting is read when a take starts; turning it off or on mid-take
  leaves that take as it is. The sheet's Size row shows the size. Screen and LCD takes are unchanged.
- **Show keyboard shortcuts** (the sheet's View section, on by default): turned off, the panel draws no computer-key
  labels ("F3 2", "TAB", "F5/C") and centres the keys' and buttons' names in the space the labels used. The keys
  still work. The setting is remembered for every instance, and Device video takes follow it.

## 0.6.0 (2026-10-23): seven new cores, video recording, Shift-click to hold

### Video recording (Standalone)

The Standalone app records the firmware playing as a movie: a red record button at the panel's top-left corner (the
dot pulses while recording, with the take's time), Cmd+Shift+R, or the settings sheet's new **Video** section. Takes go
to `~/Movies/FM1VST/<firmware>-<version>-<YYYYMMDD-HHMMSS>.mp4`; "Show in Finder" after each. Plug-ins leave it out
(the DAW records).

- The picture is drawn by FM1VST itself, never a screen capture: no Screen Recording permission, and covering or
  moving the window changes nothing. The whole FM-1 (as the device view draws it, pressed keys and buttons lit), the
  screen view, or the LCD alone pixel for pixel (nearest-neighbour, 720 or 1080 square); 720p or 1080p, 30 or 60 fps;
  H.264 (the hardware encoder) in `.mp4` or `.mov`.
- The sound is FM1VST's own output, AAC 48 kHz stereo 256 kbps. An optional mic / line input from the audio device
  (a mono channel or a stereo pair, a gain, as a second audio track or mixed in, an optional monitor): macOS asks for
  the microphone permission the first time it is turned on, and the input is opened only while recording or
  monitoring.
- One clock: the audio's sample count; every video frame is placed on it, so picture and sound stay in sync over any
  length (measured: under 0.1 ms off over 30 s, no drift). A firmware switch or restart ends the take cleanly; a crash
  or a full disk keeps what was written up to the last two seconds.

### LOOM-8, a new core

`loom`: Charles Vestal's [LOOM-8](https://github.com/charlesvestal/fm1-loom) (GPL-3.0-only, on fm1-base and
felucca-bsp, MPL-2.0), a pocket groovebox: eight tracks on nine engines, a 64-step sequencer with locks, weave, scenes
and a song, and a user sample bank loaded over USB. Pinned at **v0.6.1** (2026-10-22), LOOM-8's first release without
"-beta" (it joined at v0.6-beta, a beta on purpose while every LOOM-8 release was one): chord mode on Steps, the b/w
theme, the filter type "off" moved past bp12 (older projects and user presets migrate on load).

- Built like AMB-1 on the fm1base glue, unmodified; its second core's jobs run in order on the host's thread, as in
  LOOM-8's own simulator and browser emulator (the same split render, the same sums).
- The managers answer: the samples page and `tools/loom_samples.py` (the user sample bank), fm1-base's backup page
  (backup and restore of the projects and user presets, SEL on the panel to confirm), the installer's identity
  (FM-1_10000601) and its log readout, a screen reader. "Show to editors" names the port "LOOM-8 FM-1 (FM1VST)" and
  links the samples page.
- **In the public release** (21 cores and the fm1emu engine): its factory 909 hi-hat ships unchanged, the owner's
  call ("ship the original, it is from the emulated 909 on the schwung firmware for Ableton Move that Charles Vestal
  made"); the About page's credits name that origin. X0X stays gated (CORES-PLAN.md 6).

### Mini-Tone, FMini-1, Skiff and GR!MM, four new cores; DUELL public

All four are in the public release, each pinned at its latest stable release (research/cores-2026-10-22/SURVEY.md):

| core | firmware | pin | glue |
|---|---|---|---|
| `minitone` | [Mini-Tone](https://github.com/eldontyrellcorp/Mini-Tone) by Stephane Schmitz: Felucca 1.5 with six tracks and SID, CHIP, DUALVCO, ANALOG4, BRAIDS, SWARMER, FMTONE, WAVETONE, FMDRUM and TB303 engines | 1.0.1 (5e5d09c) | felucca_web |
| `fmini` | [FMini-1](https://github.com/ruppert/fmini-1) by ruppert: a three-oscillator Minimoog-style monosynth on Felucca 1.6.1, 100 factory patches | 1.8.0 (ab0f5c8) | felucca_web (its 3 s splash) |
| `skiff` | [Skiff](https://github.com/illuminus5/skiff) by illuminus5: a six-track groovebox, 14 engines, songs, PERFORM scenes (the FM-1 board) | 1.4 (c01fa1e) | felucca_web |
| `grimm` | [GR!MM](https://github.com/GRiMMBIENT/grimm) by GRiMMBIENT: dark ambient on Dinghy, four tracks, seven sources, granular freeze, reverbs to infinite | 1.0 (815ca6b) | dinghy, on its browser shim |

- Each runs its firmware's own browser unit, unmodified, and matches it (the golden checks: the felucca_web three
  screen and audio identical to their `web/emu/felucca_web.c`; GR!MM's screen identical to its `tests/host.c`).
- The managers answer: the three felucca_web cores' web editors (INFO, backup LIST / GET / PUT, user presets); GR!MM's
  editor page (F0 7D 47 52: INFO, GET, PUT of sounds, slots and settings; its sample upload); each installer's
  identity (Mini-Tone FM-1_910, FMini-1 FM-1_918, Skiff FM-1_714, GR!MM FM-1_966, as their release builds). "Show to
  editors" names the ports as the units do ("Felucca", FMini-1's "FM-1 Midi") and links the FMini-1, Skiff and GR!MM
  editors.
- Mini-Tone's repository lacks the MIT and Apache-2.0 texts its LICENSING.md names: FM1VST supplies them (its About
  page's credits, and the release's licences/cores/minitone/LICENSES/); tools/package_release.sh now checks that
  every licence file a core's LICENSING.md names is in the release. Skiff's credits say its SLICE loops BREAK and FUNK
  are AI-generated (the YuE2 model). FMini-1's few artist-named patch titles are names only.
- **DUELL is public** (the owner's call): the core is the unmodified v1.0, named "DUELL (unofficial build)"
  with its commit, which satisfies its NOTICE.md naming terms; its credits say so and carry NOTICE.md and CREDITS.md.

### PIGEON, a new core

`pigeon`: The Shrimp Blimp's [PIGEON](https://github.com/TheShrimpBlimp/pigeon) (GPL-3.0-only, on Felucca 1.5.1), a
performance sampler after the SP-404 and the PO-33: two chopped songs (MP3 or IMA ADPCM, up to 32 chops each) and a
16-pad kit, a 64-step sequencer with four notes a step, patterns A-D and an arrangement. Pinned at **v0.4.1**
(8f34e81), its latest stable release (the Hub offers 0.5.0-beta.1).

- The firmware's own browser unit on the felucca_web glue, unmodified, with its MP3 decoder (`ko_mp3.c` and libmad
  0.15.1b) built from its tree.
- **The sample bank**: as on the FM-1, the 500 KiB bank lives in the 1 MiB NOR (the extents PIGEON's package frees
  for it), so it is part of the core's flash image: saved with the plugin state and presets, kept across a power
  cycle. No bank ships with the release, so a fresh PIGEON is silent until one is loaded the device's way: PIGEON's
  sample loader or `tools/ko_bank.py upload` (the editor protocol's bank commands). "Show to editors" names the port
  "PIGEON (FM1VST)" and links the sample loader.
- The managers answer: the bank (negotiate, upload, export, erase, diagnostics), the editor's backup, the installer's
  identity (FM-1_900).
- **In the public release**. Its credits name the splash logo's artist
  (Dendy0097), libmad and the ported DSP's notices.

### Tonitor, a new core

`tonitor`: Nuno Zimas's [Tonitor](https://github.com/nzimas/tonitor) (GPL-3.0-only, on Felucca and SLOOP), firmware
for acousmatic and live-ambient music, built for low vision: six tracks of generated "sound objects" on seven engines
(FM, ANIMA, CALIGULA, RUSSOLO, DRUID, BAYAREA, HIVE), free loops with overdubs, a granulator, a reverb, a delay, a
modulation matrix per track, sessions and presets. **Pinned at a240bc1 (0.55):** Tonitor has no tags or releases and
publishes several times a day; the pin is the commit holding the Firmware Hub's current package (its "2026.10.22",
firmware 0.55; 0.54 and 0.55 changed only the USB audio out, which a core builds out). Expect frequent bumps.

- Its own glue (`core-glue/tonitor`): the device's unity build with a host HAL in place of the hardware headers, and
  `main.c`'s power-on and main loop re-done on the plugin's clock. The loop runs on a coroutine: where the device
  waits for its interrupts (a new sound waiting for the audio to take it, a reply waiting for room) it yields, and
  the audio, MIDI and time move on as on the device. The second core's jobs run inline, where the device waits for
  them (the same sound as Tonitor's own two-core / one-core check).
- The managers answer: the installer's identity (FM-1_700) and the backup page's sessions and presets (LIST, READ,
  WRITE, refused when damaged). "Show to editors" names the port "FM-1 Tonitor (FM1VST)" and links the backup page.
  The update keys are ignored, as on every core.
- **In the public release.**

### Speak37, a new core

`speak37`: [Speak37](https://github.com/genkigenki/Speak37) by M. Geisler (GPL-3.0-only, on the Felucca platform),
the talking synth: every key speaks the next word of a sentence at its pitch, chords speak in harmony, nine voices
(CLASSIC .. CHOIR), 20 banks of sentences and songs plus a USER bank of 16, RHYTHM with an 808 and 16 grooves, and MOPE,
"a gloomy robot who judges your chords". Pinned at **v1.0** (a617d60), its FM-1 build (`speak37-fm1-1.0.fwsc`:
build.py BOARD=fm1speak); the SMK-37 build is a different panel, out of scope.

- Its own glue, core-glue/speak37: the device's sources unmodified, the FM-1 HAL on the host, the device's power-on and
  main loop on the plugin's clock, the device's own audio interrupt (sp_main.c).
- Saves as the unit does: the sound in use, MASTER, the sentence (the autosave; a host's save writes it at once,
  unless a voice still speaks), the 16 memories (SAVE held), the USER sentences.
- The installer's identity answers (FM-1_510, the v1.0 package's); Speak37 has no editor. "Show to editors" names the
  port "Speak37 (FM1VST)" and links its installer page.
- **In the public release**: the TMS5220's coding tables and the Speak & Spell chirp are chip constants as MAME
  tabulates them (BSD-3-Clause), the words are espeak-ng renders (no TI vocabulary); the About page carries MAME's and
  FM1 Open's (the 808, MIT) notices.

### Firmware updates

Each pin moved to its firmware's latest stable release:

| core | was | now | glue |
|---|---|---|---|
| ChoralRoot | 0.25.1 | 0.26.1 | version only |
| CoralFlower | 0.2 | 0.5 | flash_sync writes 0.4's settings log, its sequencer store, the parts' sound edits and (0.5) the patterns' own sounds and their tweak stores; the generate list (no melodee_cz1.h); the golden reference built at CR_VERSION 0.5 |
| DUELL | 0.2.20-beta | 1.0 (its first non-beta release) | the generate list (midi_map_defaults.h); the credits carry its new CREDITS.md |
| Melodee | 1.4.4 | 1.4.5 | version only; its USB port is now "Melodee FM-1", and so is the editor port's name |
| SLOOP | 2.7.1 | 2.8 | version only (gated) |
| sloopDX | 4.0 (eeec0a6) | 4.0 (tag v4.0) | none: the tag adds CI and installer changes only (gated) |
| No Man Sky FM | 0.4 | 0.5 (32e7f4c, no tag: its README's current version) | two more generated headers; projects in format 7 (gated) |
| OberVave | 1.5.1 | 1.5.3 | version only |
| Frodhes | 0.9.2 | 0.9.4 | version only; the Inter Tight font's OFL in its credits |
| FM-106 | Beta4 | Beta5 | version only (gated); Beta5 still refuses the commit to flash (the user bank does not fit its 8 KiB), as sysex_test records |

Unchanged, already at their latest stable release: Felucca 1.6.1, GHOULBOX 2.3.2, PurpleMonkey 0.11, X0X 1.1.0,
FoMni-1 0.4, FiMba-1 0.6.1, AMB-1 1.3, Fart Machine One 1.0.0, ORBIT 0.7.1, Rainbow Mode 1.1.5-rb
(upstream changed only its landing page), JIANT FM 0.9.9 (upstream's installer still calls 0.9.9 stable; its newer
builds are beta previews).

### Shift-click to hold

A mouse holds one control at a time; now several stay down. **Shift-click** a button (FX .. REC, OCT- / OCT+) or a
key and it latches: down on the click, still down after the mouse is up, marked by a ring and a dot. Plain clicks on
the others stay momentary (latch HOME, then tap keys); Shift-click latches more. Any click on a latched control lets
it go; **Esc** lets go of all of them (Esc is OCT- again once none is latched), and so do the focus leaving the editor
for good, a reboot or a firmware switch, and closing the editor. Right-click / ctrl-click still latch as before.
Shift on a knob changes nothing; the computer keys are unchanged. The first time Shift is held over the panel, a
toast says "Shift-click to hold" (once: settings.json remembers it). A power-on now lets go of whatever the panel
held, so a latched button never reaches a firmware's boot.

## 0.5.1 (2026-10-19): copy the screen

### Copy the screen

The firmware's screen can now go straight into an image editor (Photoshop, Figma, Affinity, Pixelmator, Preview's
File > New from Clipboard) for mock-ups: exactly the 240 × 240 frame the plugin shows, pixel for pixel, in the
colours it draws them.

- **Right-click (or ctrl-click) the screen**, in the device view (the panel's screen or the big LCD) and in the
  screen view, for its menu: **Copy screen** (240 × 240), **Copy screen ×2 / ×4** (480 / 960, each pixel a sharp
  block), **Save screen as PNG** (×1, ×2 or ×4; the file chooser starts at
  `~/Desktop/<firmware>-<version>-<date>-<time>.png`), **Advanced** (the raw frame), **Freeze screen** and
  **Settings…**. It works in the clean views too, with the settings out of sight. A right-click elsewhere off the
  controls still opens the settings.
- **Option + right-click** copies at once, without the menu.
- **Shift + Cmd + C** copies while the plugin has the keyboard focus. The Standalone app always gets it; some hosts
  keep the key for themselves.
- **The settings sheet** has a **Screen** row under View: Copy, and the scale (×1, ×2, ×4) that Copy and the
  shortcut use, with Save as PNG, the raw frame and Freeze in its menu.
- **On the clipboard:** a PNG (public.png) and a TIFF (public.tiff), both sRGB with no gamma or colour conversion, so
  apps that paste only one kind still get it. A short note over the screen confirms each copy ("Screen copied
  (240×240)").
- **Freeze screen** holds the shown frame while the firmware and the sound run on, so you can pick the moment to copy.
  Choose it again to unfreeze.
- **Advanced: Copy raw RGB565 (.bin)** puts the framebuffer itself on the clipboard: 115,200 bytes, RGB565
  little-endian, row by row. **Save raw RGB565 as .bin…** writes the same bytes to a file.

## 0.5.0 (2026-10-19): the firmwares' own editors and managers

### Show to editors (macOS)

A new switch in the settings sheet, **Show to editors**, makes a virtual MIDI port named like the loaded firmware's
USB port with " (FM1VST)" after it: "Felucca (FM1VST)", "ChoralRoot FM-1 (FM1VST)", "Melodee (FM1VST)", "JIANT FM
(FM1VST)" and so on. A firmware's own web editor or manager in Chrome finds FM1VST as if it were an FM-1 and talks to
the firmware running in the plugin: its info, its backup (list, download, restore) and its preset stores. The sheet
links the firmware's manager page where one is known. A second instance gets "(FM1VST 2)". The switch is saved with
the project.

- **The firmwares answer.** The cores now run their own SysEx services, as on the device: the ChoralRoot family's
  device manager and backup, Felucca's editor and backup page and those of its forks (JIANT, GHOULBOX, Rainbow,
  DUELL), Melodee's editor and shared library, the SLOOP family's editors (SLOOP, sloopDX, ORBIT, NoMansky),
  X0X's backup page, FM-106's Librarian, and the M-UPGRADE identity the installers and fm1-editor.com ask for.
- **Also while the host is stopped.** When no audio block has come for 50 ms, the port runs the firmware's clock
  itself, so a manager is answered (in a few ms) with the transport stopped, and a press on the plugin's panel still
  reaches the firmware (X0X's restore asks for SEL). A firmware's own reboot (ChoralRoot's RESTART) powers it on
  again from its flash.
- **Kept apart from the DAW.** The port's traffic never appears in the track's MIDI, and the firmware's SysEx goes
  to the port only while it is on.
- **No updates through it.** The update keys an installer sends (UBOOT, OTA start) are dropped, and the cores ignore
  them: an installer page pointed at the port cannot halt the firmware.

## 0.4.0 (2026-10-19): every Hub firmware on an emulated FM-1; ChoralRoot and Melodee

### Every Firmware Hub firmware, emulated

A new core, `fm1emu` ("FM-1 (emulated)"), runs Joakim Eriksson's [fm1-emu](https://github.com/joakimeriksson/fm1-emu)
(MIT): an emulation of the FM-1's chip that runs a firmware's own update package (`.fwsc`), so any firmware on
[The Firmware Hub](https://thefirmwarehub.com/) plays in FM1VST, not just the ones built as native cores. The settings
sheet has one firmware list for both kinds, with an All / Native / Emulated filter and engine badges; a firmware with
both offers an Engine switch. Picking a Hub firmware downloads its package once, checks its SHA-256 and size against
the Hub's catalog and keeps it in ~/Library/Application Support/FM1VST/hub/ (offline: the cached catalog, or a bundled
list). "Your own .fwsc" loads a local package, the stock M-VAVE firmware included. FM1VST bundles no firmware for
this: each package is downloaded at your request.

- **Emulated clock:** Auto, 240, 320, 360, 480 or 640 MHz. The FM-1 runs at about 320-360 MHz; Auto starts at 360 and
  steps down when this Mac can't keep up. In a DAW it waits for the transport to stop, since a step reboots the
  firmware.
- **Saves:** the emulated flash is kept in the project (about 0.5 MB, gzipped) with the package's id and SHA-256; a
  project whose package isn't cached fetches it again.
- **Source link** for each firmware, in the sheet.
- fm1-emu carries RemoteFM1's patches: the P33 power block (Melodee boots), the TIMER4 count, and the JIT and pacing
  work, so emulation renders steadily (100 ms LED averaging, as on the website).

### ChoralRoot and Melodee in the public build

ChoralRoot 0.25.1 and Melodee are no longer gated (the owner's call, 2026-10-19): the public build carries 12 cores,
and ChoralRoot is its default firmware (it was Felucca while ChoralRoot was left out). Their CZ-1 tones (Casio) and
Prophet-5 programs (Sequential) ship compiled into the firmware, as the firmwares' own packages carry them, and the
cores' credits name both owners. No raw .syx goes out: tools/package_release.sh fails a release that holds a .syx,
anything from a core's assets/cz1-factory or assets/prophet5-factory, or a file with the content of any core's .syx.
Melodee: 1.4.3 -> 1.4.4 (a release-tooling update; the firmware's only change is its version string).

## 0.3.1 (2026-10-19): an installer package

### An installer package

The release now has `FM1VST-0.3.1-macOS-arm64.pkg` beside the zip: a macOS installer with a choice of the Desktop
app (FM1VST.app into /Applications), the VST3 (into /Library/Audio/Plug-Ins/VST3) and the Audio Unit (into
/Library/Audio/Plug-Ins/Components), all three on by default. It replaces an older FM1VST in those places (the
bundles are not relocatable, so a copy elsewhere is left alone) and refreshes the Audio Unit cache after installing.
It is unsigned, like the zip: right-click > Open, or System Settings > Privacy & Security > Open Anyway (INSTALL.txt).
What it installs carries no quarantine flag, so there is no `xattr` step. A 0.3.0 copied by hand into
~/Library/Audio/Plug-Ins is not touched: delete it, or a DAW lists FM1VST twice. The zip stays, for copying by hand.

### Licences

`licences/JUCE/AGPL-3.0.txt`: the full text of the AGPLv3, the licence JUCE 8 is used under (the FSF's text).

## 0.3.0 (2026-10-18): the first public release

The first build published as a download: macOS 11 or later, Apple silicon, AU, VST3 and Standalone, ad-hoc signed
(not notarised: INSTALL.txt in the zip says how to allow it).

### 21 firmware cores

FM1VST runs FM-1 firmwares as loadable core modules (`.fm1core`), each built from its firmware's own unmodified
source (a pinned submodule), and switches between them in place. 21 firmwares build as cores (CORES-PLAN.md):

| family | cores |
|---|---|
| felucca_web | Felucca 1.6.1, GHOULBOX 2.3.2, JIANT FM 0.9.9 (0912abb), Rainbow Mode 1.1.5-rb, DUELL 0.2.20-beta |
| choralroot | ChoralRoot 0.25.1, PurpleMonkey 0.11, CoralFlower 0.2 |
| plat / fm1base | FoMni-1 0.4, FiMba-1 0.6.1, AMB-1 1.3, X0X 1.1.0, Fart Machine One 1.0.0 |
| dinghy | OberVave 1.5.1, Frodhes 0.9.2, FM-106 Beta4 |
| sloop | SLOOP 2.7.1, sloopDX 4.0, ORBIT 0.7.1, No Man Sky FM 0.4 |
| melodee | Melodee 1.4.3 |

The public build (`-DFM1_PUBLIC_BUILD=ON`) carries the 10 whose licensing is settled: **Felucca** (the default
firmware), **GHOULBOX**, **JIANT FM**, **PurpleMonkey**, **CoralFlower**, **FoMni-1**, **FiMba-1**, **AMB-1**,
**OberVave** and **Frodhes**. The other 11 are gated (third-party sound data, artwork or naming terms not yet cleared:
CORES-PLAN.md 6) and build only for personal use.

### Remote FM-1

A real M-VAVE FM-1 running the [RemoteFM1](https://quixotic7.github.io/RemoteFM1/) firmware can be the panel of the
core inside the plugin: its keys, buttons, knobs and MASTER play the core, the core's screen and LEDs show on the
unit. Vendor bulk over libusb (linked statically), SysEx as the fallback; discovery talks only to what can be an FM-1;
one instance on the Mac drives the unit at a time; the FM-1's own MIDI is filtered out of the track.

### The editor: the FM-1 alone, settings in a sheet

The editor is the FM-1 panel itself (LEDs, LCD, mouse and computer keyboard, colour themes). Everything else moved
into a settings sheet behind a corner button: the firmware browser, presets, Remote FM-1, playing, host control,
themes, view, device and About.

### Core ABI 6

The core ABI (`core-api/fm1core.h`) owns its panel struct (`fm1panel_t`, ABI 5: no firmware header in the ABI; key
velocity and aftertouch in, the LED brightness out) and carries each firmware's credits and notices (ABI 6),
shown in the About page.

### Also since 0.2.0

- The eight physical knobs as host parameters that follow the firmware's screen (the Roto-Control map), with
  Stepped mode for controllers whose knobs click in steps; the firmware's own parameters by name as an opt-in
  (`-DFM1_TIER2_SLOTS=79`).
- The panel's buttons as host parameters with Tap, Hold and Toggle-hold modes.
- One conformance test every core passes, golden checks against each firmware's own host build, `core_bench`.

## 0.2.0

Development builds only (the JUCE plugin: AU, VST3, Standalone with the ChoralRoot core); not released.
