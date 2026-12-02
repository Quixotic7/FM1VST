/* SPDX-License-Identifier: GPL-3.0-only */
/* dirent.h for the cores and tools on Windows (core-glue/common/win): opendir / readdir / closedir over the C
 * runtime's _findfirst64 / _findnext64 (no windows.h). Names are the runtime's (the ANSI code page). d_type is set
 * (DT_DIR / DT_REG). */
#ifndef FM1W_DIRENT_H
#define FM1W_DIRENT_H
#include <io.h>
#include <stdlib.h>
#include <string.h>

#define DT_UNKNOWN 0
#define DT_DIR 4
#define DT_REG 8

struct dirent {
    unsigned char d_type;
    char d_name[260];
};
typedef struct {
    intptr_t h;
    int first, done;
    struct __finddata64_t fd;
    struct dirent ent;
} DIR;

static __inline DIR *opendir(const char *path)
{
    size_t n = strlen(path);
    char *pat = (char *)malloc(n + 3);
    DIR *d;
    if (!pat)
        return NULL;
    memcpy(pat, path, n);
    if (n && path[n - 1] != '/' && path[n - 1] != '\\')
        pat[n++] = '/';
    pat[n++] = '*';
    pat[n] = 0;
    d = (DIR *)calloc(1, sizeof *d);
    if (d) {
        d->h = _findfirst64(pat, &d->fd);
        if (d->h == -1) {
            free(d);
            d = NULL;
        } else {
            d->first = 1;
        }
    }
    free(pat);
    return d;
}
static __inline struct dirent *readdir(DIR *d)
{
    if (!d || d->done)
        return NULL;
    if (!d->first && _findnext64(d->h, &d->fd) != 0) {
        d->done = 1;
        return NULL;
    }
    d->first = 0;
    strncpy(d->ent.d_name, d->fd.name, sizeof d->ent.d_name - 1);
    d->ent.d_name[sizeof d->ent.d_name - 1] = 0;
    d->ent.d_type = (d->fd.attrib & _A_SUBDIR) ? DT_DIR : DT_REG;
    return &d->ent;
}
static __inline int closedir(DIR *d)
{
    if (!d)
        return -1;
    _findclose(d->h);
    free(d);
    return 0;
}
#endif
