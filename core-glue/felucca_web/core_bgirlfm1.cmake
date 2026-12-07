# SPDX-License-Identifier: GPL-3.0-only
# BGIRL-FM1 0.0.2 (https://github.com/track-forge/bgirl-fm1, tag v0.0.2 = b4c033b; Doug Smith's (dougbtv) electro
# groovebox, a GPL-3.0-only derivative of Felucca 1.8.1 imported under felucca/, its submodules felucca/firmware/engines
# = Felucca-Engines @ d026007 (MIT) and felucca/firmware/bsp = felucca-bsp @ 5942e68 (MPL-2.0): SUBMODULES_RECURSIVE).
# The felucca_web family's core (fw_core.h over the firmware's own felucca/web/emu/felucca_web.c, unmodified;
# cmake/FM1Cores.cmake fm1_add_core), as Felucca 1.8's (core_felucca.*), in felucca/ (GEN_ROOT), with felucca-bsp's
# chip/ and boards/fm1/ and firmware/hal on the include path as its web/emu/build.sh puts them.
# The device's build, not the browser preview's: the release's FM-1 package is the hardware asset profile
# (docs/MIAMI_USER_SLOT.md: BGIRL_HARDWARE_ASSETS=1 tools/generate.py, then felucca/build.sh, whose tools/build.py
# build_app adds -DBGIRL_PACK_DANCERS -DBGIRL_MIAMI_SLOT). So the generate step is tools/generate.py with
# BGIRL_HARDWARE_ASSETS=1 (felucca's build.py generate() with the bgirl-hardware font preset and no CC0 sample sets, the
# vocoder tables, the packed dancer rows, an empty speech bank, the Miami Bass vocals as a separate user-slot image
# (bgirl_miami_slot.h, the release's miami.slot: not compiled into the firmware) and the boot logo), and the same two
# defines. The Firmware Hub's install is firmware-only, as this core: the optional Miami Bass vocal pack is not in
# the flash (its slot reads empty until the BGIRL web installer writes it, as on a unit installed from the Hub).
# FELUCCA_VERSION "v0.0.2": build.py --release 0.0.2 (the tag's; the release's package name bgirl-fm1-v0.0.2.fwsc);
# its identity FM-1_247101 (build.py PRODUCT since b4c033b, every build's) is core_bgirlfm1.c's FELUCCA_ID.
# GATED (the boot logo, see fm1_add_core); hosted on RemoteFM1FW only, the owner's call of 2026-12-07: a gated core
# builds only with -DFM1_PUBLIC_BUILD=OFF.
set(_bg ${CMAKE_SOURCE_DIR}/cores/bgirl-fm1)
set(_bg_ver 0.0.2)
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
fm1_add_core(bgirlfm1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_bg} GEN_ROOT felucca
             UNIT core_bgirlfm1.c DESC core_bgirlfm1_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             SUBMODULES_RECURSIVE
             CREDITS "BGIRL-FM1 by Doug Smith (dougbtv) and track-forge, a GPL-3.0-only derivative of Felucca by Leo Kuroshita (Hügelton Instruments). Felucca-Engines and the Fukiai icon font (Hügelton Instruments), MIT. felucca-bsp (Hügelton Instruments and contributors) and the key readings after fm1-base (Charles Vestal), MPL-2.0. DaisySP (Electrosmith, Emilie Gillet) and Rings (Emilie Gillet), MIT. msfa (Google Inc., Pascal Gauthier), Apache-2.0. The Hügelton Sample Pack, CC0 1.0. Inter Tight font (The Inter Project Authors), SIL OFL 1.1. The SH-ISH patches are recipes from settings of the author's own Roland SH-01A (no samples). The CREW dancers are drawn from videos by stevedore, with the author's permission. The chrome BGIRL wordmark has its own use terms (assets/branding/README.md), not the GPL."
             GATED "shows the chrome BGIRL wordmark on its boot screen (assets/branding/bgirl-lcd-transparent.png, an AI image edit whose rights the repository marks unresolved, not under the GPL)"
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h felucca_tables.h felucca_fm6.h felucca_samples.h
                 felucca_adpcm.h bgirl_dancer_rows.h bgirl_speech.h bgirl_vocals.h bgirl_miami_slot.h bgirl_logo.h
             GEN_PYTHON "(__import__('os').environ.update(BGIRL_HARDWARE_ASSETS='1'), __import__('sys').path.insert(0, '../tools'), __import__('runpy').run_path('../tools/generate.py', run_name='__main__'))"
             VERSION ${_bg_ver}
             DEFINES FELUCCA_VERSION="v${_bg_ver}" BGIRL_PACK_DANCERS BGIRL_MIAMI_SLOT
             INCLUDES ${_bg}/felucca/firmware/hal ${_bg}/felucca/firmware/bsp/chip ${_bg}/felucca/firmware/bsp/boards/fm1)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the combined GPL, Felucca's
# LICENSING.md and CREDITS.md, the component texts for what is compiled in (Felucca-Engines' and Fukiai's MIT,
# felucca-bsp's MPL-2.0, DaisySP's and Rings' MIT, msfa's Apache-2.0, Inter Tight's OFL), the wordmark's terms and the
# CREW dancers' and SH-ISH patches' provenance. Not snes_spc's LGPL (FELUCCA_ADPCM off), DotGothic16 (the web page's
# labels) nor the JieLi SDK's Apache-2.0 (device packages only).
fm1_add_rfm1(bgirlfm1 AUTHORS "Doug Smith (dougbtv)" "Leo Kuroshita (Hügelton Instruments)"
             HOSTED_DESPITE_GATE "the chrome BGIRL wordmark with unresolved rights on the boot screen: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "Felucca licensing (felucca/LICENSING.md)=felucca/LICENSING.md"
                           "Felucca credits (felucca/CREDITS.md)=felucca/CREDITS.md"
                           "MIT (Felucca-Engines in {name})=felucca/LICENSES/MIT-Felucca-Engines.txt"
                           "MIT (Fukiai in {name})=felucca/LICENSES/MIT-Fukiai.txt"
                           "MPL-2.0 (felucca-bsp in {name})=felucca/LICENSES/MPL-2.0-felucca-bsp.txt"
                           "MIT (DaisySP in {name})=felucca/LICENSES/MIT-DaisySP.txt"
                           "MIT (Rings in {name})=felucca/LICENSES/MIT-Rings.txt"
                           "Apache-2.0 (msfa in {name})=felucca/LICENSES/Apache-2.0-msfa.txt"
                           "OFL-1.1 (Inter Tight in {name})=felucca/LICENSES/OFL-InterTight.txt"
                           "the BGIRL wordmark's terms (assets/branding/README.md)=assets/branding/README.md"
                           "the CREW dancers' sources (assets/crew/README.md)=assets/crew/README.md")
