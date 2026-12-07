# SPDX-License-Identifier: GPL-3.0-only
# Bigorna build 125 (https://github.com/nzimas/bigorna, commit fd374e0, no tag): rhythmic noise, power noise,
# industrial and IDM after the Elektron Digitone II, by Nuno Zimas, built on his Tonitor. Its own hand-written glue
# in Tonitor's folder and shape (core-glue/tonitor: bigorna_hal.h, bigorna_hal/fm1_flash.h, bigorna_firmware.h,
# bigorna_fw.c, core_bigorna.c, after tonitor_hal.h .. core_tonitor.c) over the unmodified submodule cores/bigorna.
# THE PIN: Bigorna has no tags or GitHub releases: the Firmware Hub's latest is the pin (its source is the main tree,
# no srcref). The submodule is at fd374e0 ("Site: publish build 125"), the commit that holds docs/firmware/bigorna.fwsc,
# the package the Hub serves (bigorna-2026.11.26+aaa7a424, sha256 aaa7a424.., the same file; the Hub's "2026.12.03"
# is a later site-only commit, 70fbb75, which changes no firmware file); its firmware commit is d76ecb3, tools/build.py
# BUILD 125: version "BUILD 125", identity FM-1_8125 (FM-1_8 and the build, three digits). A bump: the commit of the
# Hub's next package, and BUILD from its tools/build.py.
# Generate: tools/build.py generate() runs gen_tables.py, gen_font.py, gen_logo.py (Pillow; the fonts from the TTFs
# in the tree) and gen_speech.py (the screen reader's words, tools/speech_words.txt).
# -Dsection(x)=aligned(4): dsp.h's POOL / FAST / DLYMEM section attributes, which Mach-O rejects.
fm1_add_core(bigorna ${CMAKE_CURRENT_LIST_DIR} SOURCE ${CMAKE_SOURCE_DIR}/cores/bigorna UNIT core_bigorna.c
             DESC core_bigorna_desc.c FAMILY tonitor LICENSE GPL-3.0-only
             GEN fw_tables.h fw_font.h fw_logo.h speech_dict.h
             INCLUDES ${CMAKE_CURRENT_LIST_DIR}/bigorna_hal
             CREDITS "Bigorna by Nuno Zimas (github.com/nzimas/bigorna), built on his Tonitor, itself built on Felucca (Leo Kuroshita, Hugelton Instruments) and SLOOP (isod89), with the dual-core start and mailbox and the TRS MIDI IN parser from Melodee (Kerem Kilic, Ellic Studio). OVERDRIVE's RAT and FOLD, its diode table and DRUM's AB NOISE after the LXR firmware (Erica Synths, GPL-3.0). The machines follow the Elektron Digitone II's behaviour and parameters as its manual describes them, with no Elektron code or data. The screen's type is Terminus Bold and Atkinson Hyperlegible Bold (the Braille Institute), the logo's lettering Michroma, SIL Open Font License 1.1. The screen reader is a Klatt-style formant voice with its own word list."
             CREDITS_FILES LICENSING.md assets/fonts/AtkinsonHyperlegible-OFL.txt assets/fonts/Michroma-OFL.txt
                           assets/fonts/Terminus-LICENSE.txt
             VERSION 125
             FLAGS "-Dsection(x)=aligned(4)" -DFW_ID="FM-1_8125" -DFW_VERSION="BUILD 125")
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the firmware's own (its LICENSE,
# LICENSING.md, the fonts')
fm1_add_rfm1(bigorna AUTHORS "Nuno Zimas"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Atkinson Hyperlegible font in {name})=assets/fonts/AtkinsonHyperlegible-OFL.txt"
                           "OFL-1.1 (the Michroma font in {name})=assets/fonts/Michroma-OFL.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
