/* SPDX-License-Identifier: GPL-3.0-only */
#ifdef _WIN32
/* The coroutine (coro.h) on Windows: a fiber. The resumer's thread becomes a fiber for the length of each resume
 * (ConvertThreadToFiber, undone afterwards when it was not one already), so any thread may resume, serialised, as
 * with ucontext. The stack is the fiber's own (committed as it grows, a guard page below it: the OS's). */
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <stdlib.h>
#include "coro.h"

struct fm1coro {
    void *fiber, *back;                 /* the coroutine's; the resumer's */
    void (*fn)(void *);
    void *arg;
    size_t stack_len;
    int started, done;
    uint32_t resumes;
    uint8_t *lowest;                    /* the deepest stack address seen at a yield (the high-water mark) */
    uint8_t *top;                       /* the stack's top, from the fiber's first frame */
};

static fm1coro_t *cur;

static void note_depth(fm1coro_t *c)
{
    volatile uint8_t here = 0;
    uint8_t *p = (uint8_t *)&here;
    if (!c->lowest || p < c->lowest)
        c->lowest = p;
}

static VOID CALLBACK fiber_main(LPVOID arg)
{
    fm1coro_t *c = (fm1coro_t *)arg;
    volatile uint8_t top = 0;
    c->top = (uint8_t *)&top;
    c->fn(c->arg);
    c->done = 1;
    cur = NULL;
    for (;;)
        SwitchToFiber(c->back);         /* (a fiber must never return) */
}

fm1coro_t *fm1coro_new(void (*fn)(void *), void *arg, size_t stack_bytes)
{
    fm1coro_t *c;
    if (!fn)
        return NULL;
    if (!stack_bytes)
        stack_bytes = FM1CORO_STACK;
    c = (fm1coro_t *)calloc(1, sizeof *c);
    if (!c)
        return NULL;
    c->stack_len = stack_bytes;
    c->fn = fn;
    c->arg = arg;
    /* (reserve the whole stack, commit 64 KiB: the rest is committed as it is touched) */
    c->fiber = CreateFiberEx(64 * 1024, stack_bytes, FIBER_FLAG_FLOAT_SWITCH, fiber_main, c);
    if (!c->fiber) {
        free(c);
        return NULL;
    }
    return c;
}

int fm1coro_resume(fm1coro_t *c)
{
    int converted = 0;
    if (cur)
        return -1;
    if (!c || c->done)
        return 0;
    if (!IsThreadAFiber()) {
        if (!ConvertThreadToFiberEx(NULL, FIBER_FLAG_FLOAT_SWITCH))
            return 0;
        converted = 1;
    }
    c->started = 1;
    c->resumes++;
    c->back = GetCurrentFiber();
    cur = c;
    SwitchToFiber(c->fiber);
    cur = NULL;
    if (converted)
        ConvertFiberToThread();
    return c->done ? 0 : 1;
}

void fm1coro_yield(void)
{
    fm1coro_t *c = cur;
    if (!c)
        return;
    note_depth(c);
    cur = NULL;
    SwitchToFiber(c->back);
    cur = c;
}

void fm1coro_park(void)
{
    fm1coro_t *c = cur;
    if (!c)
        return;
    c->done = 1;
    cur = NULL;
    for (;;)
        SwitchToFiber(c->back);         /* (never returns: the stack stays as it was) */
}

int fm1coro_inside(void) { return cur != NULL; }
int fm1coro_done(const fm1coro_t *c) { return c ? c->done : 1; }
uint32_t fm1coro_resumes(const fm1coro_t *c) { return c ? c->resumes : 0; }

size_t fm1coro_stack_peak(const fm1coro_t *c)
{
    /* (an estimate: the deepest point seen at a yield, not every frame ever pushed) */
    if (!c || !c->started || !c->top || !c->lowest || c->lowest > c->top)
        return 0;
    return (size_t)(c->top - c->lowest) + 256u;
}

void fm1coro_free(fm1coro_t *c)
{
    if (!c || c == cur)
        return;
    if (c->fiber)
        DeleteFiber(c->fiber);
    free(c);
}

#else
/* The coroutine (coro.h), on ucontext. _XOPEN_SOURCE before any header: without it macOS's ucontext_t lacks the
 * machine context its functions write (a smaller struct, memory overwritten). */
#define _XOPEN_SOURCE 700
#ifdef __APPLE__
#define _DARWIN_C_SOURCE 1                      /* (MAP_ANON) */
#endif
#include "coro.h"

#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

#if defined(__clang__) || defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif

#define FILL 0xA5u

struct fm1coro {
    ucontext_t ctx, back;               /* the coroutine's; the resumer's */
    void (*fn)(void *);
    void *arg;
    uint8_t *map;                       /* the mapping: guard page + stack */
    size_t map_len, page, stack_len;
    int started, done;
    uint32_t resumes;
};

static fm1coro_t *cur;                  /* the coroutine running now, or NULL */

static void trampoline(void)
{
    fm1coro_t *c = cur;
    c->fn(c->arg);
    c->done = 1;
    cur = NULL;
    setcontext(&c->back);               /* (never returns) */
}

fm1coro_t *fm1coro_new(void (*fn)(void *), void *arg, size_t stack_bytes)
{
    fm1coro_t *c;
    long pg = sysconf(_SC_PAGESIZE);
    size_t page = pg > 0 ? (size_t)pg : 16384u;
    if (!fn)
        return NULL;
    if (!stack_bytes)
        stack_bytes = FM1CORO_STACK;
    stack_bytes = (stack_bytes + page - 1u) / page * page;
    c = (fm1coro_t *)calloc(1, sizeof *c);
    if (!c)
        return NULL;
    c->map_len = stack_bytes + page;
    c->map = (uint8_t *)mmap(NULL, c->map_len, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (c->map == (uint8_t *)MAP_FAILED) {
        free(c);
        return NULL;
    }
    mprotect(c->map, page, PROT_NONE);  /* the guard page: the stack grows down into it */
    c->page = page;
    c->stack_len = stack_bytes;
    c->fn = fn;
    c->arg = arg;
    return c;
}

int fm1coro_resume(fm1coro_t *c)
{
    if (cur)
        return -1;
    if (!c || c->done)
        return 0;
    if (!c->started) {
        c->started = 1;
        getcontext(&c->ctx);
        c->ctx.uc_stack.ss_sp = c->map + c->page;
        c->ctx.uc_stack.ss_size = c->stack_len;
        c->ctx.uc_link = NULL;
        makecontext(&c->ctx, trampoline, 0);
        /* (macOS's makecontext zeroes the whole stack: the high-water mark's fill goes in after it, below the top
         * where the first frame starts) */
        memset(c->map + c->page, FILL, c->stack_len - 256u);
    }
    c->resumes++;
    cur = c;
    swapcontext(&c->back, &c->ctx);
    cur = NULL;
    return c->done ? 0 : 1;
}

void fm1coro_yield(void)
{
    fm1coro_t *c = cur;
    if (!c)
        return;
    cur = NULL;
    swapcontext(&c->ctx, &c->back);
    cur = c;                            /* (resumed: fm1coro_resume set it too) */
}

void fm1coro_park(void)
{
    fm1coro_t *c = cur;
    if (!c)
        return;
    c->done = 1;
    cur = NULL;
    setcontext(&c->back);               /* (never returns: the stack stays as it was) */
}

int fm1coro_inside(void) { return cur != NULL; }
int fm1coro_done(const fm1coro_t *c) { return c ? c->done : 1; }
uint32_t fm1coro_resumes(const fm1coro_t *c) { return c ? c->resumes : 0; }

size_t fm1coro_stack_peak(const fm1coro_t *c)
{
    size_t i;
    if (!c)
        return 0;
    if (!c->started)
        return 0;
    for (i = 0; i < c->stack_len - 256u && c->map[c->page + i] == FILL; i++)
        ;
    return c->stack_len - i;
}

void fm1coro_free(fm1coro_t *c)
{
    if (!c || c == cur)
        return;
    munmap(c->map, c->map_len);
    free(c);
}
#endif
