/* SPDX-License-Identifier: GPL-3.0-only */
/* Forced first into every unit of the OPLBend Tracker firmware (core_oplbendtracker.cmake: oplbend_fw.c and the
 * tracker's C / C++ wrappers). The firmware brings its own C library (firmware/compat/fm1_libc.c, fm1_fs.c: malloc on
 * its own heap, printf into a RAM log, a FILE that is its flash file system, exit / abort = its fatal screen), which on
 * the chip and in the VST plugin (a library of its own) replaces the toolchain's. In a core it would share one wasm
 * module with the glue and the host shim, which need the real ones (the flash file, the log): so every name it
 * defines is renamed here, in its own units only. The firmware calls its own, the glue Emscripten's. */
#pragma once
#define malloc obt_malloc
#define free obt_free
#define calloc obt_calloc
#define realloc obt_realloc
#define exit obt_exit
#define abort obt_abort
#define _exit obt__exit
#define __cxa_pure_virtual obt_cxa_pure_virtual
#define printf obt_printf
#define fprintf obt_fprintf
#define vfprintf obt_vfprintf
#define snprintf obt_snprintf
#define sprintf obt_sprintf
#define vsnprintf obt_vsnprintf
#define vsprintf obt_vsprintf
#define puts obt_puts
#define putchar obt_putchar
#define fopen obt_fopen
#define fclose obt_fclose
#define fread obt_fread
#define fwrite obt_fwrite
#define fseek obt_fseek
#define ftell obt_ftell
#define feof obt_feof
#define ferror obt_ferror
#define fflush obt_fflush
#define fgetc obt_fgetc
#define fgets obt_fgets
#define fputc obt_fputc
#define fputs obt_fputs
#define rewind obt_rewind
#define remove obt_remove
#define rename obt_rename
#define mkdir obt_mkdir
#define opendir obt_opendir
#define readdir obt_readdir
#define closedir obt_closedir
#define stat obt_stat
#define stdin obt_stdin
#define stdout obt_stdout
#define stderr obt_stderr
#define strcasecmp obt_strcasecmp
#define strncasecmp obt_strncasecmp
#define main obt_tracker_main
