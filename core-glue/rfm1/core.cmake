# SPDX-License-Identifier: GPL-3.0-only
# The .rfm1 engine (core-glue/rfm1/README.md): rfm1_core.c on wasm3 (third_party/wasm3, MIT), a core module that runs
# an .rfm1 firmware the plugin gives it (fm1core_boot_option "file"), as build/cores/rfm1.fm1core. Like the fm1emu
# engine it carries no firmware: it is bundled (FM1_EXTRA_CORE_*) in every build, the public one too, and not in
# FM1_CORE_IDS (the per-core loops expect a core that sounds without a file). wasm3's library, fm1_wasm3, is made by
# fm1_rfm1_finish (cmake/FM1Rfm1.cmake) in every build.
#
# Its conformance test runs tests/core_conformance.cpp on a cart given by FM1_RFM1_TEST_FILE (a machine-local .rfm1,
# Felucca's by default: build-fm1emu/rfm1/felucca-1.8.4.rfm1 from RemoteFM1FW's release), registered when it exists.
set(_rfm1_glue ${CMAKE_CURRENT_LIST_DIR})
set(FM1_RFM1_MODULE ${CMAKE_BINARY_DIR}/cores/rfm1.fm1core)
add_library(rfm1_core MODULE ${_rfm1_glue}/rfm1_core.c ${FM1_COMMON_DIR}/rfm1_host.c)
set_target_properties(rfm1_core PROPERTIES PREFIX "" SUFFIX ".fm1core" OUTPUT_NAME rfm1 C_STANDARD 11
                      LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/cores RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/cores)
target_include_directories(rfm1_core PRIVATE ${FM1_CORE_API_DIR} ${FM1_COMMON_DIR})
# (rfm1_host.c's compile-time cart: none; the engine sets the running cart's id and folders: rfm1_fs_cart)
target_compile_definitions(rfm1_core PRIVATE FM1CORE_ID="rfm1" FM1CORE_VERSION="${PROJECT_VERSION}")
target_link_libraries(rfm1_core PRIVATE fm1_wasm3)
if(FM1_CL)
    fm1_cl_options(_rfm1_opt -O2 -Wall -Wextra -std=gnu11 ${FM1_CORE_PLATFORM_FLAGS})
    target_compile_options(rfm1_core PRIVATE ${_rfm1_opt})
else()
    target_compile_options(rfm1_core PRIVATE -O2 -Wall -Wextra)
endif()
if(APPLE)
    target_link_options(rfm1_core PRIVATE "-Wl,-exported_symbol,_fm1core_*")
elseif(NOT WIN32)
    find_package(Threads REQUIRED)
    target_link_libraries(rfm1_core PRIVATE Threads::Threads)
endif()
if(MATH_LIB)
    target_link_libraries(rfm1_core PRIVATE ${MATH_LIB})
endif()

list(APPEND FM1_EXTRA_CORE_IDS rfm1)
list(APPEND FM1_EXTRA_CORE_TARGETS rfm1_core)
list(APPEND FM1_EXTRA_CORE_FILES ${FM1_RFM1_MODULE})
set_property(GLOBAL PROPERTY FM1_CORE_GLUE_rfm1 ${_rfm1_glue})
set_property(GLOBAL PROPERTY FM1_CORE_FAMILY_rfm1 rfm1)
set_property(GLOBAL PROPERTY FM1_CORE_LICENSE_rfm1 "GPL-3.0-only AND MIT")
set_property(GLOBAL PROPERTY FM1_CORE_VERSION_rfm1 "${PROJECT_VERSION}")
set_property(GLOBAL PROPERTY FM1_CORE_COMMIT_rfm1 "6b8bcb1e07bf26ebef09a7211b0a37a446eafd52")   # (wasm3 v0.5.0, vendored: never empty, the manifest is read with a tab IFS)
set_property(GLOBAL PROPERTY FM1_CORE_SOURCE_rfm1 "${CMAKE_SOURCE_DIR}/third_party/wasm3")

set(FM1_RFM1_TEST_FILE ${CMAKE_SOURCE_DIR}/build-fm1emu/rfm1/felucca-1.8.4.rfm1 CACHE FILEPATH
    "an .rfm1 for the .rfm1 engine's conformance test (RemoteFM1FW's Felucca)")
set(FM1_RFM1_FANTASY_FILE ${CMAKE_SOURCE_DIR}/build-fm1emu/rfm1/elasticat-0.6.101.rfm1 CACHE FILEPATH
    "Elasticat's .rfm1, for fantasy_test_rfm1 (a Fantasy CFW through the .rfm1 engine)")
function(fm1_rfm1_engine_tests)
    if(NOT TARGET core_conformance)
        return()
    endif()
    add_dependencies(core_conformance rfm1_core)
    if(NOT EXISTS ${FM1_RFM1_TEST_FILE})
        message(STATUS "rfm1 engine: ${FM1_RFM1_TEST_FILE} not found: core_conformance_rfm1 not registered")
        return()
    endif()
    # a Fantasy CFW through the engine: tests/fantasy_test.cpp's scenario on Elasticat's .rfm1 (the folder, the input)
    if(TARGET fantasy_test AND EXISTS ${FM1_RFM1_FANTASY_FILE})
        get_property(_ec_glue GLOBAL PROPERTY FM1_CORE_GLUE_elasticat)
        add_test(NAME fantasy_test_rfm1 COMMAND fantasy_test ${FM1_RFM1_MODULE} ${_ec_glue}/test_folder
                                                ${_ec_glue}/test_project.flash)
        set_tests_properties(fantasy_test_rfm1 PROPERTIES TIMEOUT 600 ENVIRONMENT
            "FM1EMU_HOME=${CMAKE_BINARY_DIR}/fantasy_rfm1_home;FM1_RFM1_FILE=${FM1_RFM1_FANTASY_FILE}")
        add_dependencies(fantasy_test rfm1_core)
    endif()
    set(_out ${CMAKE_BINARY_DIR}/conformance/rfm1)
    file(MAKE_DIRECTORY ${_out})
    add_test(NAME core_conformance_rfm1
             COMMAND core_conformance ${FM1_RFM1_MODULE} rfm1 rfm1 "GPL-3.0-only AND MIT"
                     ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/conformance_rfm1.txt ${_out})
    set_tests_properties(core_conformance_rfm1 PROPERTIES TIMEOUT 600
        ENVIRONMENT "FM1EMU_HOME=${CMAKE_BINARY_DIR}/conformance/home;FM1_RFM1_FILE=${FM1_RFM1_TEST_FILE}")
endfunction()
cmake_language(DEFER CALL fm1_rfm1_engine_tests)
