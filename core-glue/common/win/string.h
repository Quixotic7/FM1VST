/* SPDX-License-Identifier: GPL-3.0-only */
/* string.h for the cores and tools on Windows: the C runtime's, plus POSIX strtok_r (the runtime's three-argument
 * strtok_s is the same function) and strcasecmp / strncasecmp. */
#include_next <string.h>
#ifndef FM1W_STRING_H
#define FM1W_STRING_H
#ifndef strtok_r
#define strtok_r strtok_s
#endif
#ifndef strcasecmp
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
#endif
#endif
