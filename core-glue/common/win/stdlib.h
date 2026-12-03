/* SPDX-License-Identifier: GPL-3.0-only */
/* stdlib.h for the cores and tools on Windows: the C runtime's, plus POSIX realpath (the C runtime's _fullpath: an
 * absolute, normalised path; links are not resolved, and a missing path fails as realpath does). */
#include_next <stdlib.h>
#ifndef FM1W_STDLIB_H
#define FM1W_STDLIB_H
#include <io.h>
static __inline char *realpath(const char *path, char *resolved)
{
    char *r = _fullpath(resolved, path, resolved ? 4096 : 0), *p;
    if (r && _access(r, 0) != 0) {
        if (!resolved)
            free(r);
        return NULL;
    }
    for (p = r; p && *p; p++)          /* (forward slashes, as POSIX code compares and joins them; Windows takes both) */
        if (*p == '\\')
            *p = '/';
    return r;
}
#endif
