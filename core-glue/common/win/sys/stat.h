/* SPDX-License-Identifier: GPL-3.0-only */
/* sys/stat.h for the cores and tools on Windows: the C runtime's, plus S_ISDIR / S_ISREG and POSIX mkdir(path, mode)
 * (the mode is ignored). */
#include_next <sys/stat.h>
#ifndef FM1W_SYS_STAT_H
#define FM1W_SYS_STAT_H
#include <direct.h>                    /* (its mkdir(path) declared first: the macro below never meets it) */
#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & _S_IFMT) == _S_IFDIR)
#endif
#ifndef S_ISREG
#define S_ISREG(m) (((m) & _S_IFMT) == _S_IFREG)
#endif
#define mkdir(path, mode) _mkdir(path)
#endif
