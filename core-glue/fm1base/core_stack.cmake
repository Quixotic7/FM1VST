# SPDX-License-Identifier: GPL-3.0-only
# STACK 4.22-beta (https://github.com/perawoga2-coder/stack, tag v4.22-beta = ff4c846; Maker Hip's eight-track
# groovebox with 69 built-in sounds, samples from the Burger Studio app, a step sequencer, a looper and PERFORM:
# MPL-2.0, the app in stack/app). STACK has no stable release: the pin is the Firmware Hub's latest, v4.22-beta. The
# repository has no fm1-base of its own (build.sh checks fm1-base out into stack/base at stack/BASE_COMMITS.txt's
# commits): the glue pins that one beside it, cores/stack-fm1-base = fm1-base @ 2bb8e74 with its submodule bsp =
# felucca-bsp @ 2bd9dbe (BASE_COMMITS.txt's two). Both unmodified. core_stack.c is the fm1-base glue after
# core_fmy262.c (the same fm1-base). The app has no "o2" units. The generate step is fm1-base's build.py generate()
# with the globals its main() sets from the app's directory (APP = stack/app, CONF from its fm1.toml, GEN = its
# build/gen): the fonts (fm1-base's Barlow Semi Condensed), the screen reader's words and fm1.toml's gen line
# (tools/gen_version.py: stack_version.h from stack/VERSION); one Python expression, run in stack/app (GEN_ROOT) with
# the pinned fm1-base's tools on the path. Not gated.
set(_sk ${CMAKE_SOURCE_DIR}/cores/stack)
set(_sk_base ${CMAKE_SOURCE_DIR}/cores/stack-fm1-base)
set(_sk_ver 4.22-beta)
# (the manager checks out the core's own submodule only: the configure checks out this one, with its bsp, when empty)
if(NOT EXISTS ${_sk_base}/device/plat_fm1.c OR NOT EXISTS ${_sk_base}/bsp/chip/ota.c)
    execute_process(COMMAND git -C ${CMAKE_SOURCE_DIR} -c protocol.file.allow=always submodule update --init --recursive
                            cores/stack-fm1-base RESULT_VARIABLE _rc ERROR_VARIABLE _err)
    if(NOT EXISTS ${_sk_base}/device/plat_fm1.c OR NOT EXISTS ${_sk_base}/bsp/chip/ota.c)
        message(FATAL_ERROR "stack core: cores/stack-fm1-base (fm1-base @ 2bb8e74, with its bsp) is not checked out: "
                            "run git submodule update --init --recursive cores/stack-fm1-base (${_err})")
    endif()
endif()
# build.sh --release 4.22-beta (build.py): APP_VERSION the release in capitals, "4.22-BETA" (stack_version.h says the
# same); the package identity fm1.toml's id_prefix (FM-1_34) + the major, minor and patch as two digits each:
# FM-1_34042200
string(TOUPPER "${_sk_ver}" _sk_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_sk_ver}")
set(_sk_id "FM-1_34")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _sk_id "0")
    endif()
    string(APPEND _sk_id "${_d}")
endforeach()
set(_sk_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../../../stack-fm1-base/tools') or __import__('build'))")
fm1_add_core(stack ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_sk} UNIT core_stack.c DESC core_stack_desc.c
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "STACK by Maker Hip (Hippie Maker), MPL-2.0. Sounds: Maker Hip's own Rock kit and FM bank, the Hügelton Sample Pack by Leo Kuroshita (CC0 1.0), Versilian Studios VCSL by Sam Gossner (CC0 1.0), and audio rendered from Felucca's presets, with thanks to Felucca by Leo Kuroshita (Hügelton Instruments). Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h stack_version.h GEN_ROOT stack/app GEN_PYTHON "${_sk_gen}" PYTHON_NEEDS raqm
             VERSION ${_sk_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_sk_app_ver}" FELUCCA_ID="${_sk_id}"
             INCLUDES ${_sk}/stack/app ${_sk_base}/include ${_sk_base}/device ${_sk_base}/lib)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: STACK's MPL-2.0, its licensing,
# credits and sound list (stack/app/SOUNDS.md: every built-in sound's source and licence), fm1-base's MPL-2.0 with its
# notes and credits, felucca-bsp's MPL-2.0 with its notes, the Barlow OFL
fm1_add_rfm1(stack
             AUTHORS "Maker Hip"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "{name} licensing (stack/LICENSING.md)=stack/LICENSING.md"
                           "{name} credits (stack/CREDITS.md)=stack/CREDITS.md"
                           "{name} sounds (stack/app/SOUNDS.md)=stack/app/SOUNDS.md"
                           "MPL-2.0 (fm1-base, LICENSE)=${_sk_base}/LICENSE"
                           "fm1-base licensing (LICENSING.md)=${_sk_base}/LICENSING.md"
                           "fm1-base credits (CREDITS.md)=${_sk_base}/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, bsp/LICENSE)=${_sk_base}/bsp/LICENSE"
                           "felucca-bsp licensing (bsp/LICENSING.md)=${_sk_base}/bsp/LICENSING.md"
                           "felucca-bsp notice (bsp/NOTICE)=${_sk_base}/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=${_sk_base}/assets/fonts/Barlow-OFL.txt")
