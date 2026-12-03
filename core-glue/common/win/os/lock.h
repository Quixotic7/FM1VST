/* SPDX-License-Identifier: GPL-3.0-only */
/* macOS's os_unfair_lock for the cores on Windows (the emulator units of ChoralRoot and its forks lock the panel with
 * it): an SRW lock, which is just as small and unfair. */
#ifndef FM1W_OS_LOCK_H
#define FM1W_OS_LOCK_H
#include "../fm1w_kernel32.h"

typedef fm1w_srw_t os_unfair_lock;
typedef os_unfair_lock *os_unfair_lock_t;
#define OS_UNFAIR_LOCK_INIT {0}
static __inline void os_unfair_lock_lock(os_unfair_lock_t l) { fm1w_AcquireSRWLockExclusive(l); }
static __inline void os_unfair_lock_unlock(os_unfair_lock_t l) { fm1w_ReleaseSRWLockExclusive(l); }
static __inline _Bool os_unfair_lock_trylock(os_unfair_lock_t l) { return fm1w_TryAcquireSRWLockExclusive(l) != 0; }
static __inline void os_unfair_lock_assert_owner(const os_unfair_lock *l) { (void)l; }
static __inline void os_unfair_lock_assert_not_owner(const os_unfair_lock *l) { (void)l; }
#endif
