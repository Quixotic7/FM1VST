# SPDX-License-Identifier: GPL-3.0-only
# Tentacletunes' firmwares (NYMA, ABYSS), what their core_<id>.cmake share (included by each; not picked up by the
# top-level glob).
#
# tentacle_vfs(<id> <source dir>): writes the clang -ivfsoverlay (its path in <id>_vfs) that has every hardware header
# the firmware's unit includes (its felucca-bsp copy's, firmware/bsp, and Felucca's firmware/hal/fm1_uart.h) read as
# tentacle_hal.h. The bsp's usb.c, usb_host.c (off), ota.c, libc.c and fm1_led_anim.h stay the real ones.
# tentacle_deps(<id>): after fm1_add_core, the files the compiler's dependency list has under other names.
include_guard(GLOBAL)
set(TENTACLE_GLUE_DIR ${CMAKE_CURRENT_LIST_DIR})

function(tentacle_vfs id src)
    set(vfs ${CMAKE_BINARY_DIR}/core_vfs/${id}.yaml)
    set(roots "")
    foreach(h bsp/chip/fm1_time bsp/chip/fm1_sys bsp/chip/fm1_irq bsp/chip/fm1_guard bsp/chip/fm1_timer
              bsp/chip/fm1_flash bsp/chip/fm1_usb bsp/chip/fm1_cc bsp/chip/fm1_xip bsp/chip/fm1_gpio
              bsp/chip/fm1_cpu1_stop bsp/boards/fm1/fm1_input bsp/boards/fm1/fm1_adc
              bsp/boards/fm1/fm1_lcd_hw bsp/boards/fm1/fm1_audio hal/fm1_uart)
        if(roots)
            string(APPEND roots ", ")
        endif()
        string(APPEND roots "{ \"type\": \"file\", \"name\": \"${src}/firmware/${h}.h\", \"external-contents\": \"${TENTACLE_GLUE_DIR}/tentacle_hal.h\" }")
    endforeach()
    file(WRITE ${vfs}.in "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ ${roots} ] }\n")
    configure_file(${vfs}.in ${vfs} COPYONLY)
    set(${id}_vfs ${vfs} PARENT_SCOPE)
endfunction()

function(tentacle_deps id)
    if(TARGET core_${id}_obj)
        set_property(SOURCE ${TENTACLE_GLUE_DIR}/core_${id}.c APPEND PROPERTY OBJECT_DEPENDS
                     ${TENTACLE_GLUE_DIR}/tentacle_hal.h ${TENTACLE_GLUE_DIR}/tentacle_glue.h
                     ${CMAKE_BINARY_DIR}/core_vfs/${id}.yaml)
    endif()
endfunction()
