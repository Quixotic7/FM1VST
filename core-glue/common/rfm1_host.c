/* SPDX-License-Identifier: GPL-3.0-only */
/* rfm1_host.h natively: the shared RemoteFM1 folder served to a Fantasy CFW built as a native core
 * (docs/VIRTUAL-CARTS.md sections 3 and 4). In an .rfm1 build the functions are the module's imports and this unit is
 * empty.
 *
 * The host (FM1VST) gives the folder with fm1core_fs_root() (fm1core.h); until it does, every request fails with
 * FS_ENOFOLDER and the cart runs without its files, as before. Requests are served by one IO thread of this module
 * (per loaded instance: the module's globals are per instance). The thread reads into a staging buffer of its own;
 * rfm1_fs_poll copies the result into the cart's buffer when the cart asks for it, so the cart's memory is only ever
 * written during one of its own calls (the section 4 contract), and fs_cancel never races with a write into it.
 *
 * Virtual paths: /audio/.. is <root>/audio/.. (shared, read), /code/.. is <root>/code/<id>/.. (read), /data/.. is
 * <root>/data/<id>/.. (read and write), <id> the core's id (FM1CORE_ID). What the cart may do is its manifest's
 * folders (FM1CORE_FANTASY_FOLDERS, from fm1_add_rfm1 VIRTUAL FOLDERS; default audio:r,code:r,data:rw); writes only
 * ever go to /data. "..", ".", empty parts, backslashes, drive letters and links out of the folder are refused
 * (FS_EACCES). Hidden files (a leading '.') are not listed. */
#include "rfm1_host.h"

#if !(defined FM1CORE_RFM1 && defined __wasm__)

#include "fm1core.h"   /* FM1CORE_EXPORT, the fm1core_fs_root / fm1core_fantasy prototypes' names */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

#ifndef FM1CORE_ID
#define FM1CORE_ID "core"
#endif
#ifndef FM1CORE_FANTASY_FOLDERS
#define FM1CORE_FANTASY_FOLDERS "audio:r,code:r,data:rw"
#endif
#ifndef FM1CORE_FANTASY_NEEDS
#define FM1CORE_FANTASY_NEEDS "fs1"
#endif
#ifndef FM1CORE_FANTASY_WANTS
#define FM1CORE_FANTASY_WANTS ""
#endif

#define FSH_PATH_MAX 4096        /* a host path, UTF-8 */
#define FSH_VPATH_MAX 1024       /* a virtual path */

/* ------------------------------------------------------------------------------------- the platform layer --- */
#ifdef _WIN32
typedef SRWLOCK fsh_lock_t;
typedef CONDITION_VARIABLE fsh_cond_t;
typedef HANDLE fsh_thread_t;
static fsh_lock_t g_lock = SRWLOCK_INIT;
static fsh_cond_t g_cond = CONDITION_VARIABLE_INIT;
static void lk(void) { AcquireSRWLockExclusive(&g_lock); }
static void ulk(void) { ReleaseSRWLockExclusive(&g_lock); }
static void cwait(void) { SleepConditionVariableSRW(&g_cond, &g_lock, INFINITE, 0); }
static void csignal(void) { WakeAllConditionVariable(&g_cond); }

static wchar_t *wide(const char *s)          /* UTF-8 -> UTF-16, malloc'ed (NULL: no memory) */
{
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    wchar_t *w;
    if (n <= 0)
        return NULL;
    w = (wchar_t *)malloc((size_t)n * sizeof *w);
    if (w)
        MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
    return w;
}
static int narrow(const wchar_t *w, char *out, int cap)   /* UTF-16 -> UTF-8: bytes, or -1 */
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, out, cap, NULL, NULL);
    return n > 0 ? n - 1 : -1;
}
static int32_t err_of(DWORD e)
{
    switch (e) {
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
    case ERROR_INVALID_NAME:
        return FS_ENOENT;
    case ERROR_ACCESS_DENIED:
    case ERROR_SHARING_VIOLATION:
        return FS_EACCES;
    case ERROR_DISK_FULL:
    case ERROR_HANDLE_DISK_FULL:
        return FS_ENOSPC;
    default:
        return FS_EIO;
    }
}
#else
typedef pthread_mutex_t fsh_lock_t;
typedef pthread_cond_t fsh_cond_t;
typedef pthread_t fsh_thread_t;
static fsh_lock_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static fsh_cond_t g_cond = PTHREAD_COND_INITIALIZER;
static void lk(void) { pthread_mutex_lock(&g_lock); }
static void ulk(void) { pthread_mutex_unlock(&g_lock); }
static void cwait(void) { pthread_cond_wait(&g_cond, &g_lock); }
static void csignal(void) { pthread_cond_broadcast(&g_cond); }
static int32_t err_of(int e)
{
    switch (e) {
    case ENOENT:
    case ENOTDIR:
        return FS_ENOENT;
    case EACCES:
    case EPERM:
    case EROFS:
        return FS_EACCES;
    case ENOSPC:
    case EDQUOT:
        return FS_ENOSPC;
    default:
        return FS_EIO;
    }
}
#endif

/* ------------------------------------------------------------------------------------------------- state --- */
enum { SL_FREE = 0, SL_QUEUED, SL_RUNNING, SL_DONE };

typedef struct {
    int32_t id;                  /* > 0 while in use */
    int state, canceled;
    int32_t op, len, result;
    int64_t offset;
    void *buf;                   /* the cart's */
    uint8_t *stage;              /* ours: what the IO thread reads into / writes from */
    int32_t nbytes;              /* bytes of stage to copy into buf at the poll */
    char path[FSH_PATH_MAX];     /* the host path */
} fsh_slot_t;

static fsh_slot_t g_slot[FS_MAX_INFLIGHT];
/* the cart: its id (the /code and /data folders) and its manifest's folders, by default the core's own (compile
 * time); a host that runs other carts (the .rfm1 engine, core-glue/rfm1) sets them with rfm1_fs_cart() */
static char g_cart_id[64] = FM1CORE_ID;
static char g_cart_folders[128] = FM1CORE_FANTASY_FOLDERS;
static int32_t g_next_id = 1;
static char g_root[FSH_PATH_MAX];            /* "" = no folder */
static int32_t g_changed;
static int g_thread_on, g_stop;
static fsh_thread_t g_thread;

/* --------------------------------------------------------------------------------- virtual -> host path --- */
static int folder_mode(const char *name)      /* the manifest's mode for one folder: bit 1 read, bit 2 write */
{
    const char *f = g_cart_folders;
    size_t n = strlen(name);
    while (*f) {
        const char *e = strchr(f, ',');
        size_t len = e ? (size_t)(e - f) : strlen(f);
        if (len > n && !strncmp(f, name, n) && (f[n] == ':' || f[n] == '=')) {
            int m = 0;
            size_t i;
            for (i = n + 1; i < len; i++)
                m |= f[i] == 'r' ? 1 : f[i] == 'w' ? 2 : 0;
            return m;
        }
        f = e ? e + 1 : f + len;
    }
    return 0;
}

static int is_write(int32_t op) { return op == FS_WRITE || op == FS_DELETE || op == FS_MKDIR; }

/* the host path for a virtual one (g_root held), or an error; *top: 0 audio, 1 code, 2 data */
static int32_t resolve(const char *vp, int32_t n, int32_t op, char *out, size_t cap, int *top)
{
    static const char *const tops[3] = {"audio", "code", "data"};
    char v[FSH_VPATH_MAX];
    int32_t i, start, t = -1, mode;
    size_t w;
    if (!vp || n < 2 || n >= (int32_t)sizeof v || vp[0] != '/')
        return n < 2 && n > 0 && vp && vp[0] == '/' ? FS_EACCES : FS_ENOENT;
    memcpy(v, vp, (size_t)n);
    v[n] = 0;
    if (n > 1 && v[n - 1] == '/')     /* (a folder's trailing slash) */
        v[--n] = 0;
    /* each part: not empty, not . or .., no backslash, colon or control character */
    for (i = 1, start = 1; i <= n; i++) {
        if (i == n || v[i] == '/') {
            int32_t len = i - start;
            if (len == 0 || (len == 1 && v[start] == '.') || (len == 2 && v[start] == '.' && v[start + 1] == '.'))
                return FS_EACCES;
            if (start == 1) {
                int k;
                for (k = 0; k < 3; k++)
                    if ((int32_t)strlen(tops[k]) == len && !strncmp(v + 1, tops[k], (size_t)len))
                        t = k;
            }
            start = i + 1;
        } else if (v[i] == '\\' || v[i] == ':' || (unsigned char)v[i] < 0x20 || v[i] == 0x7F) {
            return FS_EACCES;
        }
    }
    if (t < 0)
        return FS_EACCES;                 /* nothing outside the three */
    mode = folder_mode(tops[t]);
    if (is_write(op) ? (t != 2 || !(mode & 2)) : !(mode & 1))
        return FS_EACCES;
    if (is_write(op) && n == 5)           /* (/data itself is the host's: made by it, never written, as in the browser) */
        return FS_EACCES;
    if (!g_root[0])
        return FS_ENOFOLDER;
    /* <root>/<top>[/<id>]<rest> */
    w = (size_t)snprintf(out, cap, "%s/%s%s%s%s", g_root, tops[t], t ? "/" : "", t ? g_cart_id : "",
                         v + 1 + strlen(tops[t]));
    if (w >= cap)
        return FS_ENOENT;
#ifdef _WIN32
    {
        char *p;
        for (p = out; *p; p++)
            if (*p == '/')
                *p = '\\';
    }
#endif
    *top = t;
    return 0;
}

/* make the cart's own folder (<root>/data/<id>, <root>/code/<id>) and every folder above it */
static void make_dirs(const char *dir)
{
    char p[FSH_PATH_MAX];
    size_t i, n = strlen(dir);
    if (n >= sizeof p)
        return;
    memcpy(p, dir, n + 1);
    for (i = 1; i <= n; i++) {
        if (i == n || p[i] == '/' || p[i] == '\\') {
            char c = p[i];
            p[i] = 0;
#ifdef _WIN32
            if (!(i == 2 && p[1] == ':')) {
                wchar_t *w = wide(p);
                if (w) {
                    CreateDirectoryW(w, NULL);
                    free(w);
                }
            }
#else
            mkdir(p, 0755);
#endif
            p[i] = c;
        }
    }
}

/* the path stays inside the root once links are followed (section 3); a missing path is checked by its parent */
static int inside_root(const char *path)
{
#ifdef _WIN32
    wchar_t *wr = wide(g_root), *wp = wide(path);
    wchar_t fr[FSH_PATH_MAX], fp[FSH_PATH_MAX];
    int ok = 0;
    HANDLE hr = INVALID_HANDLE_VALUE, hp = INVALID_HANDLE_VALUE;
    if (!wr || !wp)
        goto out;
    hr = CreateFileW(wr, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING,
                     FILE_FLAG_BACKUP_SEMANTICS, NULL);
    hp = CreateFileW(wp, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING,
                     FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (hp == INVALID_HANDLE_VALUE) {
        /* (missing: its parent decides) */
        wchar_t *slash = wcsrchr(wp, L'\\');
        if (!slash || hr == INVALID_HANDLE_VALUE) {
            ok = hr != INVALID_HANDLE_VALUE;
            goto out;
        }
        *slash = 0;
        hp = CreateFileW(wp, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING,
                         FILE_FLAG_BACKUP_SEMANTICS, NULL);
        if (hp == INVALID_HANDLE_VALUE) {
            ok = 1;                        /* (nothing there at all: the operation itself fails with ENOENT) */
            goto out;
        }
    }
    if (hr == INVALID_HANDLE_VALUE)
        goto out;
    {
        DWORD nr = GetFinalPathNameByHandleW(hr, fr, FSH_PATH_MAX, 0);
        DWORD np = GetFinalPathNameByHandleW(hp, fp, FSH_PATH_MAX, 0);
        if (nr && np && nr < FSH_PATH_MAX && np < FSH_PATH_MAX && np >= nr && !_wcsnicmp(fr, fp, nr) &&
            (fp[nr] == 0 || fp[nr] == L'\\'))
            ok = 1;
    }
out:
    if (hr != INVALID_HANDLE_VALUE)
        CloseHandle(hr);
    if (hp != INVALID_HANDLE_VALUE)
        CloseHandle(hp);
    free(wr);
    free(wp);
    return ok;
#else
    char rr[PATH_MAX], rp[PATH_MAX], tmp[FSH_PATH_MAX];
    size_t nr;
    if (!realpath(g_root, rr))
        return 0;
    if (!realpath(path, rp)) {
        char *slash;
        snprintf(tmp, sizeof tmp, "%s", path);
        slash = strrchr(tmp, '/');
        if (!slash)
            return 0;
        *slash = 0;
        if (!realpath(tmp, rp))
            return 1;                      /* (nothing there: the operation fails with ENOENT) */
    }
    nr = strlen(rr);
    return !strncmp(rr, rp, nr) && (rp[nr] == 0 || rp[nr] == '/');
#endif
}

/* -------------------------------------------------------------------------------------- the operations --- */
static void put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v, p[1] = (uint8_t)(v >> 8), p[2] = (uint8_t)(v >> 16), p[3] = (uint8_t)(v >> 24);
}

static int32_t do_stat(const char *path, uint8_t *rec)
{
    uint64_t size;
    uint32_t mtime, dir;
#ifdef _WIN32
    WIN32_FILE_ATTRIBUTE_DATA a;
    wchar_t *w = wide(path);
    BOOL ok = w ? GetFileAttributesExW(w, GetFileExInfoStandard, &a) : FALSE;
    DWORD e = GetLastError();
    free(w);
    if (!ok)
        return err_of(e);
    dir = (a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? 1u : 0u;
    size = dir ? 0 : ((uint64_t)a.nFileSizeHigh << 32 | a.nFileSizeLow);
    {
        uint64_t t = (uint64_t)a.ftLastWriteTime.dwHighDateTime << 32 | a.ftLastWriteTime.dwLowDateTime;
        t /= 10000000u;                    /* 100 ns since 1601 -> s */
        mtime = t > 11644473600ull ? (uint32_t)(t - 11644473600ull) : 0u;
    }
#else
    struct stat st;
    if (stat(path, &st) != 0)
        return err_of(errno);
    dir = S_ISDIR(st.st_mode) ? 1u : 0u;
    size = dir ? 0 : (uint64_t)st.st_size;
    mtime = (uint32_t)st.st_mtime;
#endif
    put_u32(rec, (uint32_t)size);
    put_u32(rec + 4, (uint32_t)(size >> 32));
    put_u32(rec + 8, mtime);
    put_u32(rec + 12, dir);
    return 16;
}

typedef struct {
    char *name;
    int dir;
} fsh_ent_t;

static int ent_cmp(const void *a, const void *b)
{
    return strcmp(((const fsh_ent_t *)a)->name, ((const fsh_ent_t *)b)->name);
}

static int32_t do_list(const char *path, int64_t from, uint8_t *out, int32_t cap, int32_t *nbytes)
{
    fsh_ent_t *e = NULL;
    size_t n = 0, have = 0, i;
    int32_t entries = 0, w = 0;
#ifdef _WIN32
    char pat[FSH_PATH_MAX + 4];
    WIN32_FIND_DATAW fd;
    HANDLE h;
    wchar_t *wp;
    DWORD attr;
    snprintf(pat, sizeof pat, "%s\\*", path);
    wp = wide(path);
    attr = wp ? GetFileAttributesW(wp) : INVALID_FILE_ATTRIBUTES;
    free(wp);
    if (attr == INVALID_FILE_ATTRIBUTES)
        return FS_ENOENT;
    if (!(attr & FILE_ATTRIBUTE_DIRECTORY))
        return FS_EIO;
    wp = wide(pat);
    h = wp ? FindFirstFileW(wp, &fd) : INVALID_HANDLE_VALUE;
    free(wp);
    if (h == INVALID_HANDLE_VALUE) {
        DWORD er = GetLastError();
        if (er == ERROR_FILE_NOT_FOUND)
            goto sorted;                   /* (empty) */
        return err_of(er);
    }
    do {
        char nm[1024];
        int len = narrow(fd.cFileName, nm, (int)sizeof nm);
        if (len <= 0 || len > 255 || nm[0] == '.')
            continue;
        if (fd.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM))
            continue;
        if (n == have) {
            fsh_ent_t *ne = (fsh_ent_t *)realloc(e, (have = have ? have * 2 : 64) * sizeof *e);
            if (!ne)
                break;
            e = ne;
        }
        e[n].name = (char *)malloc((size_t)len + 1);
        if (!e[n].name)
            break;
        memcpy(e[n].name, nm, (size_t)len + 1);
        e[n].dir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? 1 : 0;
        n++;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
#else
    DIR *d = opendir(path);
    struct dirent *de;
    if (!d)
        return errno == ENOTDIR ? FS_EIO : err_of(errno);
    while ((de = readdir(d)) != NULL) {
        size_t len = strlen(de->d_name);
        char full[FSH_PATH_MAX];
        struct stat st;
        if (!len || len > 255 || de->d_name[0] == '.')
            continue;
        if (n == have) {
            fsh_ent_t *ne = (fsh_ent_t *)realloc(e, (have = have ? have * 2 : 64) * sizeof *e);
            if (!ne)
                break;
            e = ne;
        }
        e[n].name = strdup(de->d_name);
        if (!e[n].name)
            break;
        snprintf(full, sizeof full, "%s/%s", path, de->d_name);
        e[n].dir = stat(full, &st) == 0 && S_ISDIR(st.st_mode);
        n++;
    }
    closedir(d);
#endif
#ifdef _WIN32
sorted:
#endif
    if (n)
        qsort(e, n, sizeof *e, ent_cmp);
    for (i = from > 0 ? (size_t)from : 0u; i < n; i++) {
        size_t len = strlen(e[i].name);
        if (w + 2 + (int32_t)len > cap)
            break;                         /* (an entry is never split) */
        out[w] = (uint8_t)e[i].dir;
        out[w + 1] = (uint8_t)len;
        memcpy(out + w + 2, e[i].name, len);
        w += 2 + (int32_t)len;
        entries++;
    }
    for (i = 0; i < n; i++)
        free(e[i].name);
    free(e);
    *nbytes = w;
    return entries;
}

static int32_t do_read(const char *path, int64_t off, uint8_t *out, int32_t len)
{
    if (off < 0)
        return FS_EIO;
#ifdef _WIN32
    {
        wchar_t *w = wide(path);
        HANDLE h = w ? CreateFileW(w, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                                   OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL)
                     : INVALID_HANDLE_VALUE;
        DWORD got = 0, e = GetLastError();
        LARGE_INTEGER li;
        BY_HANDLE_FILE_INFORMATION bi;
        free(w);
        if (h == INVALID_HANDLE_VALUE)
            return err_of(e);
        if (GetFileInformationByHandle(h, &bi) && (bi.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            CloseHandle(h);
            return FS_EIO;
        }
        li.QuadPart = off;
        if (!SetFilePointerEx(h, li, NULL, FILE_BEGIN) || !ReadFile(h, out, (DWORD)len, &got, NULL)) {
            e = GetLastError();
            CloseHandle(h);
            return e == ERROR_HANDLE_EOF ? 0 : err_of(e);
        }
        CloseHandle(h);
        return (int32_t)got;
    }
#else
    {
        int fd = open(path, O_RDONLY);
        ssize_t got, total = 0;
        struct stat st;
        if (fd < 0)
            return err_of(errno);
        if (fstat(fd, &st) == 0 && S_ISDIR(st.st_mode)) {
            close(fd);
            return FS_EIO;
        }
        while (total < len) {
            got = pread(fd, out + total, (size_t)(len - total), (off_t)(off + total));
            if (got < 0) {
                if (errno == EINTR)
                    continue;
                close(fd);
                return err_of(errno);
            }
            if (got == 0)
                break;
            total += got;
        }
        close(fd);
        return (int32_t)total;
    }
#endif
}

static int32_t do_write(const char *path, int64_t off, const uint8_t *in, int32_t len)
{
    const int trunc = off < 0;
    if (trunc)
        off = 0;
#ifdef _WIN32
    {
        wchar_t *w = wide(path);
        HANDLE h = w ? CreateFileW(w, GENERIC_WRITE, FILE_SHARE_READ, NULL, trunc ? CREATE_ALWAYS : OPEN_ALWAYS,
                                   FILE_ATTRIBUTE_NORMAL, NULL)
                     : INVALID_HANDLE_VALUE;
        DWORD put = 0, e = GetLastError();
        LARGE_INTEGER li;
        free(w);
        if (h == INVALID_HANDLE_VALUE)
            return err_of(e);
        li.QuadPart = off;
        if (!SetFilePointerEx(h, li, NULL, FILE_BEGIN) || (len > 0 && !WriteFile(h, in, (DWORD)len, &put, NULL))) {
            e = GetLastError();
            CloseHandle(h);
            return err_of(e);
        }
        CloseHandle(h);
        return (int32_t)put;
    }
#else
    {
        int fd = open(path, O_WRONLY | O_CREAT | (trunc ? O_TRUNC : 0), 0644);
        ssize_t put, total = 0;
        if (fd < 0)
            return err_of(errno);
        while (total < len) {
            put = pwrite(fd, in + total, (size_t)(len - total), (off_t)(off + total));
            if (put < 0) {
                if (errno == EINTR)
                    continue;
                close(fd);
                return err_of(errno);
            }
            total += put;
        }
        close(fd);
        return (int32_t)total;
    }
#endif
}

static int32_t do_delete(const char *path)
{
#ifdef _WIN32
    wchar_t *w = wide(path);
    DWORD a = w ? GetFileAttributesW(w) : INVALID_FILE_ATTRIBUTES, e;
    BOOL ok;
    if (a == INVALID_FILE_ATTRIBUTES) {
        e = GetLastError();
        free(w);
        return err_of(e);
    }
    ok = (a & FILE_ATTRIBUTE_DIRECTORY) ? RemoveDirectoryW(w) : DeleteFileW(w);
    e = GetLastError();
    free(w);
    return ok ? 0 : e == ERROR_DIR_NOT_EMPTY ? FS_EIO : err_of(e);
#else
    struct stat st;
    if (stat(path, &st) != 0)
        return err_of(errno);
    if (S_ISDIR(st.st_mode) ? rmdir(path) : unlink(path))
        return errno == ENOTEMPTY || errno == EEXIST ? FS_EIO : err_of(errno);
    return 0;
#endif
}

static int32_t do_mkdir(const char *path)
{
#ifdef _WIN32
    wchar_t *w = wide(path);
    BOOL ok = w ? CreateDirectoryW(w, NULL) : FALSE;
    DWORD e = GetLastError();
    if (!ok && e == ERROR_ALREADY_EXISTS) {
        DWORD a = GetFileAttributesW(w);
        ok = a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
        e = ERROR_FILE_EXISTS;
    }
    free(w);
    return ok ? 0 : err_of(e);
#else
    struct stat st;
    if (mkdir(path, 0755) == 0)
        return 0;
    if (errno == EEXIST && stat(path, &st) == 0 && S_ISDIR(st.st_mode))
        return 0;
    return err_of(errno);
#endif
}

/* ------------------------------------------------------------------------------------- the IO thread --- */
static void serve(fsh_slot_t *s, int32_t op, int64_t off, int32_t len)
{
    int32_t r, nb = 0;
    switch (op) {
    case FS_STAT:
        r = do_stat(s->path, s->stage);
        nb = r > 0 ? 16 : 0;
        break;
    case FS_LIST:
        r = do_list(s->path, off, s->stage, len, &nb);
        break;
    case FS_READ:
        r = do_read(s->path, off, s->stage, len);
        nb = r > 0 ? r : 0;
        break;
    case FS_WRITE:
        r = do_write(s->path, off, s->stage, len);
        break;
    case FS_DELETE:
        r = do_delete(s->path);
        break;
    case FS_MKDIR:
        r = do_mkdir(s->path);
        break;
    default:
        r = FS_EIO;
        break;
    }
    lk();
    s->result = s->canceled ? FS_ECANCELED : r;
    s->nbytes = s->canceled ? 0 : nb;
    s->state = SL_DONE;
    ulk();
}

#ifdef _WIN32
static DWORD WINAPI io_main(LPVOID arg)
#else
static void *io_main(void *arg)
#endif
{
    (void)arg;
    lk();
    for (;;) {
        fsh_slot_t *s = NULL;
        int i;
        if (g_stop)
            break;
        for (i = 0; i < FS_MAX_INFLIGHT && !s; i++)
            if (g_slot[i].state == SL_QUEUED)
                s = &g_slot[i];
        if (!s) {
            cwait();
            continue;
        }
        s->state = SL_RUNNING;
        {
            const int32_t op = s->op, len = s->len;
            const int64_t off = s->offset;
            ulk();
            serve(s, op, off, len);        /* (the slot's path and stage are only ours while RUNNING) */
            lk();
        }
    }
    ulk();
#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif
}

static int start_thread(void)                /* g_lock held */
{
    if (g_thread_on)
        return 1;
    g_stop = 0;
#ifdef _WIN32
    g_thread = CreateThread(NULL, 256 * 1024, io_main, NULL, 0, NULL);
    g_thread_on = g_thread != NULL;
#else
    g_thread_on = pthread_create(&g_thread, NULL, io_main, NULL) == 0;
#endif
    return g_thread_on;
}

static void stop_thread(void)                /* g_lock NOT held */
{
    int on;
    lk();
    on = g_thread_on;
    g_stop = 1;
    csignal();
    ulk();
    if (on) {
#ifdef _WIN32
        WaitForSingleObject(g_thread, INFINITE);
        CloseHandle(g_thread);
#else
        pthread_join(g_thread, NULL);
#endif
    }
    lk();
    g_thread_on = 0;
    ulk();
}

/* --------------------------------------------------------------------------------------- the cart's API --- */
int32_t rfm1_fs_request(int32_t op, const char *path, int32_t path_len, int64_t offset, void *buf, int32_t len)
{
    char host[FSH_PATH_MAX];
    int top = 0, i;
    int32_t r, id;
    fsh_slot_t *s = NULL;
    if (op < FS_STAT || op > FS_MKDIR || path_len < 0)
        return FS_EIO;
    if (op == FS_STAT)
        len = 16;
    if ((op == FS_LIST || op == FS_READ || op == FS_WRITE || op == FS_STAT) && (len < 0 || (len > 0 && !buf)))
        return FS_EIO;
    if (len > FS_MAX_LEN)
        len = FS_MAX_LEN;                  /* (at most 1 MiB per request: the rest is the cart's next request) */
    lk();
    r = resolve(path, path_len, op, host, sizeof host, &top);
    if (r == 0 && is_write(op)) {
        char own[FSH_PATH_MAX];
        snprintf(own, sizeof own, "%s/data/%s", g_root, g_cart_id);
        make_dirs(own);                    /* (the cart's own /data exists before its first write) */
    }
    if (r == 0 && !inside_root(host))
        r = FS_EACCES;                     /* (a link out of the folder) */
    if (r != 0) {
        ulk();
        return r;
    }
    for (i = 0; i < FS_MAX_INFLIGHT && !s; i++)
        if (g_slot[i].state == SL_FREE)
            s = &g_slot[i];
    if (!s) {
        ulk();
        return FS_EBUSY;
    }
    s->stage = len > 0 ? (uint8_t *)malloc((size_t)len) : NULL;
    if (len > 0 && !s->stage) {
        ulk();
        return FS_EIO;
    }
    if (op == FS_WRITE && len > 0)
        memcpy(s->stage, buf, (size_t)len);   /* (written from our copy: the cart's buffer is never read later) */
    if (!start_thread()) {
        free(s->stage);
        s->stage = NULL;
        ulk();
        return FS_EIO;
    }
    id = g_next_id;
    g_next_id = g_next_id >= 0x3FFFFFFF ? 1 : g_next_id + 1;
    s->id = id;
    s->op = op;
    s->len = len;
    s->offset = offset;
    s->buf = buf;
    s->canceled = 0;
    s->result = FS_PENDING;
    s->nbytes = 0;
    memcpy(s->path, host, strlen(host) + 1);
    s->state = SL_QUEUED;
    csignal();
    ulk();
    return id;
}

static fsh_slot_t *find(int32_t id)          /* g_lock held */
{
    int i;
    if (id <= 0)
        return NULL;
    for (i = 0; i < FS_MAX_INFLIGHT; i++)
        if (g_slot[i].state != SL_FREE && g_slot[i].id == id)
            return &g_slot[i];
    return NULL;
}

int32_t rfm1_fs_poll(int32_t id)
{
    int32_t r;
    fsh_slot_t *s;
    lk();
    s = find(id);
    if (!s) {
        ulk();
        return FS_ENOENT;
    }
    if (s->state != SL_DONE) {
        ulk();
        return FS_PENDING;
    }
    r = s->result;
    if (!s->canceled && s->nbytes > 0 && s->buf && s->stage)
        memcpy(s->buf, s->stage, (size_t)s->nbytes);
    free(s->stage);
    s->stage = NULL;
    s->state = SL_FREE;
    s->id = 0;
    ulk();
    return r;
}

void rfm1_fs_cancel(int32_t id)
{
    fsh_slot_t *s;
    lk();
    s = find(id);
    if (s) {
        s->canceled = 1;
        s->buf = NULL;                     /* (never written again) */
        if (s->state == SL_QUEUED) {
            s->state = SL_DONE;
            s->result = FS_ECANCELED;
        }
    }
    ulk();
}

int32_t rfm1_fs_changed(void)
{
    int32_t c;
    lk();
    c = g_changed;
    ulk();
    return c;
}

/* ------------------------------------------------------------------------------- the host's side (fm1core.h) --- */
/* (the .rfm1 engine: the cart now running; id "[a-z0-9_]{1,31}" as the format's manifest has it, folders as
 * "audio:r,data:rw"; NULL keeps what is set) */
void rfm1_fs_cart(const char *id, const char *folders)
{
    lk();
    if (id && *id && strlen(id) < sizeof g_cart_id && !strpbrk(id, "/\\:."))
        snprintf(g_cart_id, sizeof g_cart_id, "%s", id);
    if (folders && strlen(folders) < sizeof g_cart_folders)
        snprintf(g_cart_folders, sizeof g_cart_folders, "%s", folders);
    ulk();
}

FM1CORE_EXPORT void fm1core_fs_root(const char *utf8_root)
{
    if (!utf8_root || !*utf8_root) {
        int i;
        stop_thread();
        lk();
        g_root[0] = 0;
        for (i = 0; i < FS_MAX_INFLIGHT; i++)   /* (what was waiting fails: the folder went away) */
            if (g_slot[i].state == SL_QUEUED || g_slot[i].state == SL_RUNNING) {
                g_slot[i].state = SL_DONE;
                g_slot[i].result = FS_ENOFOLDER;
                g_slot[i].nbytes = 0;
            }
        g_changed++;
        ulk();
        return;
    }
    lk();
    if (strlen(utf8_root) < sizeof g_root - 64) {
        size_t n;
        snprintf(g_root, sizeof g_root, "%s", utf8_root);
        n = strlen(g_root);
        while (n > 1 && (g_root[n - 1] == '/' || g_root[n - 1] == '\\'))
            g_root[--n] = 0;               /* (no trailing separator: paths are joined with one) */
    }
    g_changed++;
    ulk();
}

#ifdef FM1CORE_FANTASY
FM1CORE_EXPORT const char *fm1core_fantasy(void)
{
    return "needs=" FM1CORE_FANTASY_NEEDS ";wants=" FM1CORE_FANTASY_WANTS ";folders=" FM1CORE_FANTASY_FOLDERS;
}
#endif

#else
typedef int fm1_rfm1_host_imports;       /* (the imports: nothing to define here) */
#endif
