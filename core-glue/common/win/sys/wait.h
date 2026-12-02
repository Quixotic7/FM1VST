/* SPDX-License-Identifier: GPL-3.0-only */
/* sys/wait.h for the cores on Windows: no child processes (unistd.h's fork fails), so waitpid fails too. */
#ifndef FM1W_SYS_WAIT_H
#define FM1W_SYS_WAIT_H
#include <errno.h>
#include "../unistd.h"
#define WNOHANG 1
#define WIFEXITED(s) (((s) & 0x7f) == 0)
#define WEXITSTATUS(s) (((s) >> 8) & 0xff)
#define WIFSIGNALED(s) (((s) & 0x7f) != 0 && ((s) & 0x7f) != 0x7f)
#define WTERMSIG(s) ((s) & 0x7f)
static __inline pid_t waitpid(pid_t pid, int *status, int options)
{
    (void)pid, (void)options;
    if (status)
        *status = 0;
    errno = ECHILD;
    return -1;
}
#endif
