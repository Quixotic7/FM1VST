/* SPDX-License-Identifier: GPL-3.0-only */
/* The few kernel32 calls the cores' POSIX shims need (core-glue/common/win: pthread.h, unistd.h, os/lock.h ..),
 * declared here instead of including windows.h, whose macros (min, max, near, far, IN, OUT, ERROR, TRUE ..) collide
 * with firmware code. A unit that included windows.h first gets its own declarations (same ABI). Windows only. */
#ifndef FM1W_KERNEL32_H
#define FM1W_KERNEL32_H
#include <stdint.h>

#ifdef _WINDOWS_                                   /* (windows.h is in: its types) */
typedef SRWLOCK fm1w_srw_t;
typedef CONDITION_VARIABLE fm1w_cv_t;
#define fm1w_AcquireSRWLockExclusive AcquireSRWLockExclusive
#define fm1w_ReleaseSRWLockExclusive ReleaseSRWLockExclusive
#define fm1w_TryAcquireSRWLockExclusive TryAcquireSRWLockExclusive
#define fm1w_SleepConditionVariableSRW SleepConditionVariableSRW
#define fm1w_WakeConditionVariable WakeConditionVariable
#define fm1w_WakeAllConditionVariable WakeAllConditionVariable
#define fm1w_GetCurrentThreadId GetCurrentThreadId
#define fm1w_Sleep Sleep
#define fm1w_SwitchToThread SwitchToThread
#define fm1w_OpenThread OpenThread
#define fm1w_WaitForSingleObject WaitForSingleObject
#define fm1w_CloseHandle CloseHandle
#else
typedef struct { void *p; } fm1w_srw_t;            /* SRWLOCK */
typedef struct { void *p; } fm1w_cv_t;             /* CONDITION_VARIABLE */
#ifdef __cplusplus
extern "C" {
#endif
__declspec(dllimport) void __stdcall AcquireSRWLockExclusive(fm1w_srw_t *);
__declspec(dllimport) void __stdcall ReleaseSRWLockExclusive(fm1w_srw_t *);
__declspec(dllimport) unsigned char __stdcall TryAcquireSRWLockExclusive(fm1w_srw_t *);
__declspec(dllimport) int __stdcall SleepConditionVariableSRW(fm1w_cv_t *, fm1w_srw_t *, unsigned long, unsigned long);
__declspec(dllimport) void __stdcall WakeConditionVariable(fm1w_cv_t *);
__declspec(dllimport) void __stdcall WakeAllConditionVariable(fm1w_cv_t *);
__declspec(dllimport) unsigned long __stdcall GetCurrentThreadId(void);
__declspec(dllimport) void __stdcall Sleep(unsigned long);
__declspec(dllimport) int __stdcall SwitchToThread(void);
__declspec(dllimport) void *__stdcall OpenThread(unsigned long, int, unsigned long);
__declspec(dllimport) unsigned long __stdcall WaitForSingleObject(void *, unsigned long);
__declspec(dllimport) int __stdcall CloseHandle(void *);
#ifdef __cplusplus
}
#endif
#define fm1w_AcquireSRWLockExclusive AcquireSRWLockExclusive
#define fm1w_ReleaseSRWLockExclusive ReleaseSRWLockExclusive
#define fm1w_TryAcquireSRWLockExclusive TryAcquireSRWLockExclusive
#define fm1w_SleepConditionVariableSRW SleepConditionVariableSRW
#define fm1w_WakeConditionVariable WakeConditionVariable
#define fm1w_WakeAllConditionVariable WakeAllConditionVariable
#define fm1w_GetCurrentThreadId GetCurrentThreadId
#define fm1w_Sleep Sleep
#define fm1w_SwitchToThread SwitchToThread
#define fm1w_OpenThread OpenThread
#define fm1w_WaitForSingleObject WaitForSingleObject
#define fm1w_CloseHandle CloseHandle
#endif
/* the C runtime's thread start and process id, declared here: UCRT's process.h also declares exit() (noreturn), and
 * a firmware unit includes these shims after core-glue/common/exit.h's exit macro, which would make the glue's
 * fm1core_exit noreturn (the code after a firmware's exit() then dropped by the compiler) */
#ifndef _INC_PROCESS
#ifdef __cplusplus
extern "C" {
#endif
__declspec(dllimport) uintptr_t __cdecl _beginthreadex(void *, unsigned, unsigned(__stdcall *)(void *), void *,
                                                       unsigned, unsigned *);
__declspec(dllimport) int __cdecl _getpid(void);
#ifdef __cplusplus
}
#endif
#endif
#define FM1W_INFINITE 0xFFFFFFFFul
#define FM1W_SYNCHRONIZE 0x00100000ul
#endif
