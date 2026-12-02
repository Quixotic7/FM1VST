/* SPDX-License-Identifier: GPL-3.0-only */
/* limits.h for the cores and tools on Windows: the C runtime's, plus POSIX PATH_MAX. */
#include_next <limits.h>
#ifndef PATH_MAX
#define PATH_MAX 4096
#endif
