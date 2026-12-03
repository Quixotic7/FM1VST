/* SPDX-License-Identifier: GPL-3.0-only */
/* unistd.h for the cores on Windows: the C runtime's io.h / direct.h under their POSIX names, getpid, usleep and
 * sleep. fork() fails (ENOSYS): a firmware's host sim forks only in its own test drivers, never on a core's path. */
#ifndef FM1W_UNISTD_H
#define FM1W_UNISTD_H
#include <direct.h>
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "fm1w_kernel32.h"

#ifndef _SSIZE_T_DEFINED
#define _SSIZE_T_DEFINED
typedef intptr_t ssize_t;
#endif
#ifndef FM1W_PID_T
#define FM1W_PID_T
typedef int pid_t;
#endif
#ifndef F_OK
#define F_OK 0
#define W_OK 2
#define R_OK 4
#define X_OK 0
#endif
#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2

static __inline int usleep(unsigned long us) { fm1w_Sleep((unsigned long)((us + 999u) / 1000u)); return 0; }
static __inline unsigned sleep(unsigned s) { fm1w_Sleep((unsigned long)s * 1000ul); return 0; }
static __inline pid_t fork(void) { errno = ENOSYS; return -1; }
static __inline int getpid(void) { return _getpid(); }
static __inline int pipe(int fds[2]) { return _pipe(fds, 65536, _O_BINARY); }

/* open() in binary mode always (the runtime's default is text: CR/LF translated, ^Z an end), O_CLOEXEC a no-op */
#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif
static __inline int fm1w_open(const char *path, int flags, ...)
{
    return _open(path, flags | _O_BINARY, _S_IREAD | _S_IWRITE);
}
#define open fm1w_open
/* positioned reads and writes (the file position moves: unlike POSIX, but no caller here shares a descriptor) */
static __inline ssize_t pread(int fd, void *buf, size_t n, long long off)
{
    if (_lseeki64(fd, off, SEEK_SET) < 0)
        return -1;
    return _read(fd, buf, (unsigned)(n > 0x7FFFFFFF ? 0x7FFFFFFF : n));
}
static __inline ssize_t pwrite(int fd, const void *buf, size_t n, long long off)
{
    if (_lseeki64(fd, off, SEEK_SET) < 0)
        return -1;
    return _write(fd, buf, (unsigned)(n > 0x7FFFFFFF ? 0x7FFFFFFF : n));
}
static __inline int ftruncate(int fd, long long len) { return _chsize_s(fd, len) == 0 ? 0 : -1; }
#endif
