# SPDX-License-Identifier: GPL-3.0-only
# fm1_add_core(): one firmware as a loadable core module (core-api/fm1core.h). Each core's call lives in its glue
# folder, core-glue/<family>/core.cmake (or core_<id>.cmake when a family has several cores), which the top-level
# CMakeLists picks up by a glob: adding a core never edits a shared file. Template (core-glue/common/README.md):
#
#   fm1_add_core(<id> ${CMAKE_CURRENT_LIST_DIR}
#       SOURCE <dir>              the firmware's submodule (cores/<name>, unmodified; absolute)
#       UNIT <file.c>             the firmware unit (glue dir relative): the firmware's sources + the glue (-w)
#       DESC <file.c>             the descriptor (its own translation unit, -Wall -Wextra)
#       [EXTRA_SOURCES <f..>]     more glue units (glue dir relative; -Wall)
#       [FAMILY <family>]         the descriptor's family (default: <id>)
#       [LICENSE <spdx>]          the firmware's licence (default GPL-3.0-only)
#       [GATED "<reason>"]        kept out of public builds (FM1_PUBLIC_BUILD=ON); no double quotes in the reason
#       [CREDITS "<text>"]        the descriptor's credits (ABI 6: the plugin's firmware info): a credit line the
#                                 author asks for, a notice ("\n" in the text: a line break)
#       [CREDITS_FILES <f..>]     notices to carry whole (SOURCE relative or absolute: LICENSES/BSD-2-Clause-x.txt),
#                                 after CREDITS, a blank line between them; read at configure time
#       generate step, one of:
#         GEN <headers..>         what <SOURCE>/<GEN_ROOT>/tools/build.py generate() writes into <GEN_ROOT>/build/gen
#           [GEN_ROOT <dir>]      (SOURCE relative; default ".": a fork whose build.py is in felucca-base/ says so)
#           [GEN_PYTHON <code>]   instead of "__import__('build').generate()" (one Python expression, no ';': a
#                                 CMake list separator; run with PYTHONPATH=<GEN_ROOT>/tools)
#           [EXTRA_GEN <cmd..>]   more generators, one command line each (parsed as a shell would: quote a
#                                 Python -c argument), run after it with the same python in <GEN_ROOT>
#                                 ("tools/gen_909_tables.py", "tools/gen_x.py --out build/gen/x.h")
#           [GEN_OUTPUTS <f..>]   what EXTRA_GEN writes outside build/gen (SOURCE relative), for the dependencies
#           [PYTHON_NEEDS <m..>]  checked at configure time: python modules ("numpy"), or "raqm" (Pillow with
#                                 libraqm). The generators run with DYLD_FALLBACK_LIBRARY_PATH=/opt/homebrew/lib set
#                                 through cmake -E env (not /bin/sh: SIP strips DYLD_* there), so Homebrew's libraqm
#                                 is found
#         NO_GEN                  nothing generated (the headers are committed)
#       version, one of:
#         VERSION <string>        given (a firmware whose version is not in a source file: APP_VER)
#         VERSION_FILE <file> VERSION_REGEX <re> [VERSION_GROUP n]   the regex's group n on the file's first
#                                 matching line (SOURCE relative)
#       [FLAGS <flags..>]         compile flags for the firmware unit ("-Dsection(x)=aligned(4)": the .pool section
#                                 attribute Mach-O rejects)
#       [INCLUDES <dirs..>] [DEFINES <defs..>]   (SOURCE/firmware/src and the gen dir are on the path already)
#       [SUBMODULES_RECURSIVE]    the firmware has submodules of its own: configure fails unless they are checked out
#       [PREFIX <XX>])            the older glues' FM1CORE_<XX>_VERSION / _COMMIT defines (optional)
#
# Every unit of the core gets FM1CORE_ID, FM1CORE_VERSION, FM1CORE_COMMIT, FM1CORE_FAMILY, FM1CORE_LICENSE (and
# FM1CORE_GATED) as string defines (core-glue/common/version.h), and core-api/ and core-glue/common/ on its include
# path; core-glue/common/{nor,fifo,coro}.c are linked into every core.
# Makes: gen_<id> (the generate step, unless NO_GEN; a second core from the same tree shares the first's), core_<id>_obj (OBJECT: the units, -O2, hidden, PIC), core_<id>
# (STATIC, for tests that link a core directly) and <id>_core (MODULE: build/cores/<id>.fm1core, exporting only
# fm1core_get); appends <id> to FM1_CORE_IDS (the bundles and the per-core tests take them from there) and records
# the glue folder, family and licence as the global properties FM1_CORE_GLUE_<id>, FM1_CORE_FAMILY_<id>,
# FM1_CORE_LICENSE_<id> (the conformance test reads <glue>/conformance.txt), and FM1_CORE_VERSION_<id>,
# FM1_CORE_COMMIT_<id>, FM1_CORE_SOURCE_<id> (the release manifest, CMakeLists.txt); a gated core a public build
# leaves out is appended to FM1_CORES_LEFT_OUT. FM1_CORE_UNIT_<id>, FM1_CORE_GATED_<id>, FM1_CORE_GEN_TARGET_<id> and
# FM1_CORE_GEN_HEADERS_<id> are for fm1_add_rfm1 (cmake/FM1Rfm1.cmake: the core as an .rfm1, the same units in Wasm).
set(FM1_COMMON_DIR ${CMAKE_CURRENT_LIST_DIR}/../core-glue/common)
get_filename_component(FM1_COMMON_DIR ${FM1_COMMON_DIR} ABSOLUTE)
set(FM1_COMMON_SOURCES ${FM1_COMMON_DIR}/nor.c ${FM1_COMMON_DIR}/fifo.c ${FM1_COMMON_DIR}/coro.c)
get_filename_component(FM1_CORE_API_DIR ${CMAKE_CURRENT_LIST_DIR}/../core-api ABSOLUTE)
set_source_files_properties(${FM1_COMMON_SOURCES} PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra;-fno-common")
set_source_files_properties(${FM1_COMMON_DIR}/rfm1_host.c PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra")
set(FM1_CORE_IDS "")
# Windows: the cores' C is compiled by clang-cl (the same clang, its GNU extensions included, on the MSVC ABI). The
# glues' GCC-style flags (here, in FLAGS and in their own set_source_files_properties) are passed to the clang driver
# as they are, "/clang:<flag>", by fm1_cores_msvc_flags() once every glue is read (CMakeLists.txt). Plain MSVC (cl)
# cannot build the firmwares (GNU C).
# the golden checks (each family's own: a core against the firmware's own host sim or reference emulator) build those
# references, POSIX programs: on by default except on Windows
if(WIN32)
    set(_golden_default OFF)
else()
    set(_golden_default ON)
endif()
option(FM1_GOLDEN_CHECKS "build and register the cores' golden checks against their firmwares' own host sims" ${_golden_default})
set(FM1_CORE_PLATFORM_FLAGS "")
set(FM1_CL OFF)
if(WIN32)
    if(NOT CMAKE_C_COMPILER_ID STREQUAL "Clang")
        message(FATAL_ERROR "Windows: the cores need clang-cl as the C compiler (-DCMAKE_C_COMPILER=clang-cl; "
                            "tools/win/configure.ps1); found ${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER}")
    endif()
    if(CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
        set(FM1_CL ON)
    endif()
    # (the C runtime's POSIX names, no deprecation noise, M_PI; clang's attribute warnings for ELF-only attributes)
    set(FM1_CORE_PLATFORM_FLAGS -D_CRT_SECURE_NO_WARNINGS -D_CRT_NONSTDC_NO_DEPRECATE -D_USE_MATH_DEFINES
                                -Wno-unknown-attributes -Wno-ignored-attributes -Wno-unused-command-line-argument)
endif()

# one GCC-style option list as clang-cl takes it: -D -U -I and CL options (/x) unchanged, generator expressions and
# SHELL: left alone, everything else handed to the clang driver whole ("/clang:-ffp-contract=off", "/clang:-include")
function(fm1_cl_options out)
    set(r "")
    set(next_too OFF)   # (the argument of a two-part driver option: -include F, -ivfsoverlay F, -isystem D, ..)
    foreach(o IN LISTS ARGN)
        if(next_too)
            list(APPEND r "/clang:${o}")
            set(next_too OFF)
        elseif(o MATCHES "^-[DUI]" OR o MATCHES "^/" OR o MATCHES "^[$]<" OR o MATCHES "^SHELL:" OR NOT o MATCHES "^-")
            list(APPEND r "${o}")
        else()
            list(APPEND r "/clang:${o}")
            if(o MATCHES "^-(include|imacros|ivfsoverlay|isystem|iquote|idirafter|Xclang)$")
                set(next_too ON)
            endif()
        endif()
    endforeach()
    set(${out} "${r}" PARENT_SCOPE)
endfunction()

# every core's object library and its sources' options through fm1_cl_options (clang-cl only; called once by the
# top-level CMakeLists after the glues are read: their own source properties are in by then)
function(fm1_cores_msvc_flags)
    if(NOT FM1_CL)
        return()
    endif()
    set(_ids ${FM1_CORE_IDS} ${ARGN})
    foreach(id IN LISTS _ids)
        set(t core_${id}_obj)
        if(NOT TARGET ${t})
            continue()
        endif()
        get_target_property(_o ${t} COMPILE_OPTIONS)
        if(_o)
            fm1_cl_options(_n ${_o})
            set_target_properties(${t} PROPERTIES COMPILE_OPTIONS "${_n}")
        endif()
        get_target_property(_srcs ${t} SOURCES)
        foreach(f IN LISTS _srcs)
            get_source_file_property(_so ${f} COMPILE_OPTIONS)
            if(_so)
                fm1_cl_options(_sn ${_so})
                set_source_files_properties(${f} PROPERTIES COMPILE_OPTIONS "${_sn}")
            endif()
        endforeach()
    endforeach()
endfunction()

# PYTHON_NEEDS: one check per (python, need), cached
function(fm1_python_check id need)
    string(MAKE_C_IDENTIFIER "FM1_PY_HAS_${need}" var)
    if(NOT DEFINED ${var})
        if(need STREQUAL "raqm")
            set(code "from PIL import features; import sys; sys.exit(0 if features.check('raqm') else 1)")
        else()
            set(code "import ${need}")
        endif()
        execute_process(COMMAND ${CMAKE_COMMAND} -E env DYLD_FALLBACK_LIBRARY_PATH=/opt/homebrew/lib
                        ${CR_PYTHON} -c "${code}" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
        if(rc EQUAL 0)
            set(${var} ON CACHE INTERNAL "")
        else()
            set(${var} OFF CACHE INTERNAL "")
        endif()
    endif()
    if(NOT ${var})
        message(FATAL_ERROR "${id} core: its generators need '${need}' in ${CR_PYTHON} "
                            "(raqm: Pillow built with libraqm, brew install libraqm; or -DCR_PYTHON=...)")
    endif()
endfunction()

function(fm1_add_core id glue)
    cmake_parse_arguments(A "NO_GEN;SUBMODULES_RECURSIVE"
        "SOURCE;UNIT;DESC;PREFIX;VERSION;VERSION_FILE;VERSION_REGEX;VERSION_GROUP;GEN_ROOT;GEN_PYTHON;FAMILY;LICENSE;GATED;CREDITS"
        "GEN;EXTRA_GEN;GEN_OUTPUTS;PYTHON_NEEDS;INCLUDES;DEFINES;FLAGS;EXTRA_SOURCES;CREDITS_FILES" ${ARGN})
    if(A_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "fm1_add_core(${id}): unknown arguments ${A_UNPARSED_ARGUMENTS}")
    endif()
    if(NOT IS_ABSOLUTE ${glue})
        set(glue ${CMAKE_SOURCE_DIR}/${glue})
    endif()
    if(NOT A_FAMILY)
        set(A_FAMILY ${id})
    endif()
    if(NOT A_LICENSE)
        set(A_LICENSE "GPL-3.0-only")
    endif()
    if(A_GATED)   # (every gated id, built or not: hub_test checks no gated firmware is in the Hub's fallback list)
        set_property(GLOBAL APPEND PROPERTY FM1_CORES_GATED_ALL ${id})
    endif()
    # a public native build bundles only the public set, tools/release/cores.tsv (each core added there by the owner's
    # call: CORES-PLAN.md 6); an un-gated core not listed there is left out too. A firmware's .rfm1 build
    # (FM1_RFM1_ONLY: nothing bundled) builds any un-gated core.
    if(FM1_PUBLIC_BUILD AND NOT FM1_RFM1_ONLY AND NOT A_GATED)
        file(STRINGS ${CMAKE_SOURCE_DIR}/tools/release/cores.tsv _pub_lines REGEX "^[a-z0-9_]+\t")
        list(TRANSFORM _pub_lines REPLACE "\t.*$" "")
        if(NOT id IN_LIST _pub_lines)
            message(STATUS "${id} core: left out of this public build (not in tools/release/cores.tsv)")
            set_property(GLOBAL APPEND PROPERTY FM1_CORES_UNLISTED ${id})
            return()
        endif()
    endif()
    if(A_GATED AND FM1_PUBLIC_BUILD)
        message(STATUS "${id} core: left out of this public build (gated: ${A_GATED})")
        set_property(GLOBAL APPEND PROPERTY FM1_CORES_LEFT_OUT ${id})
        return()
    endif()
    if(NOT A_SOURCE OR NOT A_UNIT OR NOT A_DESC)
        message(FATAL_ERROR "fm1_add_core(${id}): SOURCE, UNIT and DESC are required")
    endif()
    set(src ${A_SOURCE})
    file(GLOB _any ${src}/*)
    if(NOT _any)
        message(FATAL_ERROR "${src} is empty: run git submodule update --init --recursive")
    endif()
    # SUBMODULES_RECURSIVE: every submodule the firmware's own .gitmodules lists is checked out
    if(A_SUBMODULES_RECURSIVE)
        if(EXISTS ${src}/.gitmodules)
            file(STRINGS ${src}/.gitmodules _paths REGEX "^[ \t]*path[ \t]*=")
            foreach(_l IN LISTS _paths)
                string(REGEX REPLACE "^[ \t]*path[ \t]*=[ \t]*" "" _p "${_l}")
                string(STRIP "${_p}" _p)
                file(GLOB _sub ${src}/${_p}/*)
                if(NOT _sub)
                    message(FATAL_ERROR "${id} core: ${src}/${_p} (a submodule of the firmware) is empty: run "
                                        "git submodule update --init --recursive")
                endif()
            endforeach()
        else()
            message(WARNING "${id} core: SUBMODULES_RECURSIVE, but ${src} has no .gitmodules")
        endif()
    endif()

    # the generate step
    if(NOT A_GEN_ROOT)
        set(A_GEN_ROOT ".")
    endif()
    get_filename_component(groot ${src}/${A_GEN_ROOT} ABSOLUTE)
    set(gen ${groot}/build/gen)
    set(gen_headers "")
    if(NOT A_NO_GEN)
        if(NOT A_GEN)
            message(FATAL_ERROR "fm1_add_core(${id}): GEN <headers> or NO_GEN")
        endif()
        if(NOT EXISTS ${groot}/tools/build.py AND NOT A_GEN_PYTHON)
            message(FATAL_ERROR "${id} core: no ${groot}/tools/build.py (give GEN_PYTHON, or NO_GEN)")
        endif()
        foreach(_n IN LISTS A_PYTHON_NEEDS)
            fm1_python_check(${id} ${_n})
        endforeach()
        if(NOT A_GEN_PYTHON)
            set(A_GEN_PYTHON "__import__('build').generate()")
        endif()
        list(LENGTH A_GEN_PYTHON _n)
        if(_n GREATER 1)
            message(FATAL_ERROR "fm1_add_core(${id}): GEN_PYTHON must not contain ';' (a CMake list separator): one "
                                "expression, e.g. \"__import__('build').generate('app')\"")
        endif()
        list(TRANSFORM A_GEN PREPEND ${gen}/ OUTPUT_VARIABLE gen_headers)
        set(_outs ${A_GEN_OUTPUTS})
        list(TRANSFORM _outs PREPEND ${src}/)
        # (PYTHONUTF8: the generators read their sources as UTF-8 everywhere, as on macOS; Windows defaults to cp1252)
        set(_env ${CMAKE_COMMAND} -E env DYLD_FALLBACK_LIBRARY_PATH=/opt/homebrew/lib PYTHONUTF8=1 PYTHONPATH=${groot}/tools)
        set(_cmds COMMAND ${_env} ${CR_PYTHON} -c "${A_GEN_PYTHON}")
        foreach(_c IN LISTS A_EXTRA_GEN)
            separate_arguments(_args UNIX_COMMAND "${_c}")
            list(APPEND _cmds COMMAND ${_env} ${CR_PYTHON} ${_args})
        endforeach()
        # one generate step per tree: a second core built from the same tree (a variant) shares the first's
        string(MD5 _gkey "${groot}")
        get_property(_shared GLOBAL PROPERTY FM1_GEN_TARGET_${_gkey})
        if(_shared)
            set(gen_target ${_shared})
            message(STATUS "${id} core: shares ${_shared}'s generate step (the same tree; its GEN / EXTRA_GEN rule)")
        else()
            file(GLOB gen_scripts CONFIGURE_DEPENDS ${groot}/tools/*.py)
            # the tree's checked-out commit too: a new pin can change what the step reads (Ripple 0.6.1 renamed its
            # currents with no tools/*.py change, and the stale build/gen kept the old built-in volume)
            execute_process(COMMAND git rev-parse --absolute-git-dir WORKING_DIRECTORY ${src}
                            OUTPUT_VARIABLE _gitdir OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET RESULT_VARIABLE _gr)
            if(_gr EQUAL 0 AND EXISTS ${_gitdir}/HEAD)
                list(APPEND gen_scripts ${_gitdir}/HEAD)
            endif()
            add_custom_command(
                OUTPUT ${gen_headers} ${_outs}
                ${_cmds}
                WORKING_DIRECTORY ${groot}
                DEPENDS ${gen_scripts}
                COMMENT "${id}: generating the build/gen headers"
                VERBATIM)
            add_custom_target(gen_${id} DEPENDS ${gen_headers} ${_outs})
            set_property(GLOBAL PROPERTY FM1_GEN_TARGET_${_gkey} gen_${id})
            set(gen_target gen_${id})
        endif()
        list(APPEND gen_headers ${_outs})
    endif()

    # the version (the firmware's own string) and the commit (the submodule's HEAD)
    set(ver "dev")
    if(DEFINED A_VERSION)
        set(ver "${A_VERSION}")
    elseif(A_VERSION_FILE)
        if(NOT A_VERSION_GROUP)
            set(A_VERSION_GROUP 1)
        endif()
        file(STRINGS ${src}/${A_VERSION_FILE} _v REGEX "${A_VERSION_REGEX}")
        if(_v)
            list(GET _v 0 _v)
            string(REGEX MATCH "${A_VERSION_REGEX}" _m "${_v}")
            if(_m)
                set(ver "${CMAKE_MATCH_${A_VERSION_GROUP}}")
            endif()
        endif()
    endif()
    execute_process(COMMAND git -C ${src} rev-parse HEAD OUTPUT_VARIABLE commit OUTPUT_STRIP_TRAILING_WHITESPACE
                    ERROR_QUIET RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0 OR NOT commit)
        set(commit "unknown")
    endif()
    set(_gn "")
    if(A_GATED)
        set(_gn ", gated: ${A_GATED}")
    endif()
    message(STATUS "${id} core: version ${ver}, commit ${commit}, family ${A_FAMILY}, ${A_LICENSE}${_gn}")

    set(defs FM1CORE_ID="${id}" FM1CORE_VERSION="${ver}" FM1CORE_COMMIT="${commit}" FM1CORE_FAMILY="${A_FAMILY}"
             FM1CORE_LICENSE="${A_LICENSE}")
    if(A_GATED)
        list(APPEND defs FM1CORE_GATED="${A_GATED}")
    endif()
    if(A_PREFIX)
        list(APPEND defs FM1CORE_${A_PREFIX}_VERSION="${ver}" FM1CORE_${A_PREFIX}_COMMIT="${commit}")
    endif()
    # the credits (ABI 6): CREDITS, then each of CREDITS_FILES, as one C string in a generated header
    # (<build>/core_credits/<id>/fm1core_credits.h, FM1CORE_CREDITS; version.h includes it)
    set(_cred_inc "")
    if(DEFINED A_CREDITS OR A_CREDITS_FILES)
        set(_text "${A_CREDITS}")
        string(REPLACE "\\n" "\n" _text "${_text}")
        set(_cred_files "")
        foreach(_f IN LISTS A_CREDITS_FILES)
            if(NOT IS_ABSOLUTE ${_f})
                set(_f ${src}/${_f})
            endif()
            if(NOT EXISTS ${_f})
                message(FATAL_ERROR "${id} core: CREDITS_FILES ${_f} not found")
            endif()
            list(APPEND _cred_files ${_f})
            file(READ ${_f} _t)
            string(STRIP "${_t}" _t)
            if(NOT _text STREQUAL "")
                string(APPEND _text "\n\n")
            endif()
            string(APPEND _text "${_t}")
        endforeach()
        string(REPLACE "\\" "\\\\" _c "${_text}")
        string(REPLACE "\"" "\\\"" _c "${_c}")
        string(REPLACE "\t" "    " _c "${_c}")
        string(REPLACE "\r" "" _c "${_c}")
        string(REPLACE "\n" "\\n\" \\\n    \"" _c "${_c}")   # (a line each, continued: one macro)
        set(_cred_inc ${CMAKE_BINARY_DIR}/core_credits/${id})
        set(_h "/* generated by fm1_add_core (${id}): CREDITS / CREDITS_FILES */\n#define FM1CORE_CREDITS \\\n    \"${_c}\"\n")
        set(_old "")
        if(EXISTS ${_cred_inc}/fm1core_credits.h)
            file(READ ${_cred_inc}/fm1core_credits.h _old)
        endif()
        if(NOT _old STREQUAL _h)                  # (written only when it changed: no needless rebuild)
            file(WRITE ${_cred_inc}/fm1core_credits.h "${_h}")
        endif()
        list(APPEND defs FM1CORE_HAS_CREDITS=1)
        if(_cred_files)
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${_cred_files})
        endif()
    endif()
    set(extra ${A_EXTRA_SOURCES})
    list(TRANSFORM extra PREPEND ${glue}/)
    set(obj core_${id}_obj)
    add_library(${obj} OBJECT ${glue}/${A_UNIT} ${glue}/${A_DESC} ${extra} ${FM1_COMMON_SOURCES})
    set(_inc ${gen})
    if(EXISTS ${src}/firmware/src)
        list(APPEND _inc ${src}/firmware/src)
    endif()
    target_include_directories(${obj} PRIVATE ${_inc} ${A_INCLUDES} ${FM1_CORE_API_DIR} ${FM1_COMMON_DIR} ${_cred_inc})
    # (-fno-common: the large zero-initialised globals, the NOR image and the panel, go to bss, not __common, whose
    # alignment ld would reduce with a warning)
    target_compile_options(${obj} PRIVATE -O2 -fvisibility=hidden -fno-common ${FM1_CORE_PLATFORM_FLAGS})
    target_compile_definitions(${obj} PRIVATE ${defs} ${A_DEFINES})
    set_target_properties(${obj} PROPERTIES POSITION_INDEPENDENT_CODE ON C_STANDARD 11)
    if(FM1_CL)   # (clang-cl: CMake's C11 is strict -std=c11; the firmwares are GNU C, as AppleClang's gnu11 builds them)
        target_compile_options(${obj} PRIVATE /clang:-std=gnu11)
    endif()
    if(WIN32)    # (the POSIX and macOS headers the firmwares' host code includes: core-glue/common/win, searched last)
        target_include_directories(${obj} AFTER PRIVATE ${FM1_COMMON_DIR}/win)
    endif()
    if(NOT A_NO_GEN)
        add_dependencies(${obj} ${gen_target})
    endif()
    # the firmware's own code: warnings off (as its host builds); the generated headers are included by the unit:
    # rebuild it when they change
    set_source_files_properties(${glue}/${A_UNIT} PROPERTIES
                                COMPILE_OPTIONS "-w;${A_FLAGS}" OBJECT_DEPENDS "${gen_headers}")
    set_source_files_properties(${glue}/${A_DESC} ${extra} PROPERTIES
                                COMPILE_OPTIONS "-Wall;-Wextra")

    add_library(core_${id} STATIC $<TARGET_OBJECTS:${obj}>)
    target_include_directories(core_${id} PUBLIC ${FM1_CORE_API_DIR})
    add_library(${id}_core MODULE $<TARGET_OBJECTS:${obj}>)
    set_target_properties(${id}_core PROPERTIES PREFIX "" SUFFIX ".fm1core" OUTPUT_NAME ${id}
                          LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/cores)
    if(APPLE)
        target_link_options(${id}_core PRIVATE -Wl,-exported_symbol,_fm1core_get
                            # (fm1core.h's optional aout1 pair, where the core has it: a pattern that matches nothing is fine)
                            "-Wl,-exported_symbol,_fm1core_audio_out*"
                            # (a native Fantasy CFW's: the folder, the manifest, the live input; fm1core.h)
                            "-Wl,-exported_symbol,_fm1core_fs_root*" "-Wl,-exported_symbol,_fm1core_fantasy*"
                            "-Wl,-exported_symbol,_fm1core_audio_in*")
    endif()
    # (Windows: a DLL exports what fm1core.h declares __declspec(dllexport); MODULE makes no import library)
    if(MATH_LIB)
        target_link_libraries(core_${id} PUBLIC ${MATH_LIB})
        target_link_libraries(${id}_core PRIVATE ${MATH_LIB})
    endif()
    set_property(GLOBAL PROPERTY FM1_CORE_GLUE_${id} ${glue})
    set_property(GLOBAL PROPERTY FM1_CORE_FAMILY_${id} ${A_FAMILY})
    set_property(GLOBAL PROPERTY FM1_CORE_LICENSE_${id} ${A_LICENSE})
    set_property(GLOBAL PROPERTY FM1_CORE_VERSION_${id} "${ver}")
    set_property(GLOBAL PROPERTY FM1_CORE_COMMIT_${id} "${commit}")
    set_property(GLOBAL PROPERTY FM1_CORE_SOURCE_${id} "${src}")
    # (for fm1_add_rfm1, cmake/FM1Rfm1.cmake: the same units, built again for Wasm)
    set_property(GLOBAL PROPERTY FM1_CORE_UNIT_${id} "${glue}/${A_UNIT}")
    set_property(GLOBAL PROPERTY FM1_CORE_GATED_${id} "${A_GATED}")
    set_property(GLOBAL PROPERTY FM1_CORE_GEN_HEADERS_${id} "${gen_headers}")
    if(NOT A_NO_GEN)
        set_property(GLOBAL PROPERTY FM1_CORE_GEN_TARGET_${id} ${gen_target})
    endif()
    set(FM1_CORE_IDS ${FM1_CORE_IDS} ${id} PARENT_SCOPE)
endfunction()
