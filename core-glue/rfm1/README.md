# core-glue/rfm1: the .rfm1 engine

`rfm1.fm1core` runs an `.rfm1` firmware ([docs/RFM1-FORMAT.md](../../docs/RFM1-FORMAT.md), version 1) inside FM1VST,
as the RemoteFM1 apps do: the module in wasm3 v0.5.0 ([third_party/wasm3](../../third_party/wasm3), MIT), behind the
core ABI. It carries no firmware: like the fm1emu engine (emulated `.fwsc` packages) it is bundled in every build, and
the plugin gives it a file.

| file | what |
|---|---|
| `rfm1_core.c` | the engine: load, link, the descriptor, the entry points forwarded to the cart's flat exports |
| `core.cmake` | the module (`build/cores/rfm1.fm1core`), its tests |
| `conformance_rfm1.txt` | `tests/core_conformance.cpp`'s script for Felucca's `.rfm1` (the native felucca core's) |

## The host's side

- `fm1core_boot_option("file", "<path>")` before boot: parse, link the imports, compile, `_initialize`,
  `rfm1_version` (1), `rfm1_get(6)`, `rfm1_layout` (the panel's and the descriptor's offsets, as `rfm1_run` checks
  them). 1, or -1 (why: `fm1core_rfm1_info()` says `error=..`, `ui_info` too).
- `fm1core_rfm1_info()`: the cart, `id=..;name=..;version=..;virtual=0|1;needs=..;wants=..;folders=..;authors=..;
  memory=<MiB>;flash=<bytes>`, from its manifest.
- The descriptor stays the engine's (`id` "rfm1"); its button names, flash size, panel, keymap and credits become the
  cart's. **The panel is the cart's own**, inside its linear memory: `fm1panel_t` is laid out alike in wasm32 and a
  cart's memory never grows, so the pointer stays valid while the cart is loaded. Pointer arguments (audio, MIDI out,
  stats, ui_info, flash staging, option strings) go through an 8 KiB scratch buffer the cart allocates.
- Optional symbols forwarded when the cart exports them: `fm1core_labels_epoch` / `fm1core_label` (live labels),
  `fm1core_audio_in` / `_info` (ain1), `fm1core_fantasy` (a virtual cart's needs, wants, folders), `fm1core_fs_root`
  (the shared folder, `core-glue/common/rfm1_host.c`, set to the cart's id and folders by `rfm1_fs_cart`).
- The imports: WASI `fd_write` (the cart's log, to stderr with `FM1_RFM1_VERBOSE`), `fd_read` / `fd_close` / `fd_seek`
  (EBADF), `clock_time_get`, `proc_exit` (halted `0x100 | code`); `rfm1_host_1` (fs1). A trap halts the cart
  (`0x1FF`, `ui_info` says why). Not served yet: aout1 (more outputs), rd1 (readouts), tk1, ep1, cpu2 (core 1 runs
  inline, as a host without the thread).
- `FM1_RFM1_FILE=<path>`: the file loaded at `fm1core_get` (the tests: `core_conformance_rfm1`, `fantasy_test_rfm1`,
  `core_bench`).

## Speed

wasm3 interprets; a cart costs 10..25x a native core. On an Intel Xeon W-2275 (Windows, clang-cl), `rfm1_run`:
Felucca 1.8.4 13.3x real time, Tonitor 0.55 9.0x, ChoralRoot 0.46 5.7x, Elasticat 0.6.101 4.2x (2.4x playing four
tracks from its folder).

## Tests

`core_conformance_rfm1` (Felucca's `.rfm1`, `FM1_RFM1_TEST_FILE`: boot, screen, sound, the flash round trip, a double
load, both reboots) and `fantasy_test_rfm1` (Elasticat's `.rfm1`, `FM1_RFM1_FANTASY_FILE`: the RemoteFM1 folder and
the live input, the same RMS as the native core). Both files are machine-local (RemoteFM1FW's release,
`build-fm1emu/rfm1/` by default): the tests are registered only where they exist.
