/* SPDX-License-Identifier: GPL-3.0-only */
/* core-glue/common/rfm1_host.c natively (docs/VIRTUAL-CARTS.md 3, 4): the shared folder served to a Fantasy CFW.
 * Built with FM1CORE_ID "cart" and the folders audio:r,code:r,data:rw. Checks: no folder (FS_ENOFOLDER); the sandbox
 * (outside the three, "..", ".", backslashes, a drive letter, writes outside /data: FS_EACCES); the asynchronous
 * contract (an id, FS_PENDING until done, the result once, then the id is unknown); STAT, LIST (sorted by name, hidden
 * files left out, from an offset, never split), READ (at an offset, the end), WRITE (truncate, at an offset), MKDIR,
 * DELETE; /code and /data are the cart's own folders; cancel; the 32-request limit; fs_changed; the manifest line.
 * argv[1]: a scratch folder (emptied first). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fm1core.h"
#include "rfm1_host.h"

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#define MKDIR(p) _mkdir(p)
static void sleep_ms(int ms) { Sleep((DWORD)ms); }
static void rm_tree(const char *p)
{
    char cmd[1200];
    snprintf(cmd, sizeof cmd, "rmdir /s /q \"%s\" 2>nul", p);
    system(cmd);
}
#else
#include <sys/stat.h>
#include <unistd.h>
#define MKDIR(p) mkdir((p), 0755)
static void sleep_ms(int ms) { usleep((useconds_t)ms * 1000u); }
static void rm_tree(const char *p)
{
    char cmd[1200];
    snprintf(cmd, sizeof cmd, "rm -rf '%s'", p);
    system(cmd);
}
#endif

void fm1core_fs_root(const char *utf8_root);
const char *fm1core_fantasy(void);

static int fails;
static void check(int ok, const char *what)
{
    printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
    fails += !ok;
}

static void put_file(const char *path, const char *text)
{
    FILE *f = fopen(path, "wb");
    if (f) {
        fputs(text, f);
        fclose(f);
    }
}

/* a request run to its end: the result (or the error the request itself gave) */
static int32_t run(int32_t op, const char *path, int64_t off, void *buf, int32_t len)
{
    int32_t id = rfm1_fs_request(op, path, (int32_t)strlen(path), off, buf, len), r;
    int i;
    if (id <= 0)
        return id;
    for (i = 0; i < 2000; i++) {
        r = rfm1_fs_poll(id);
        if (r != FS_PENDING)
            return r;
        sleep_ms(1);
    }
    return -100;                                  /* (never completed) */
}

int main(int argc, char **argv)
{
    char root[1024], p[1200], buf[4096];
    int32_t r, id, c0;
    uint8_t rec[16];
    if (argc < 2) {
        printf("usage: rfm1_host_test SCRATCH_DIR\n");
        return 2;
    }
    snprintf(root, sizeof root, "%s", argv[1]);
    rm_tree(root);
    MKDIR(root);
    snprintf(p, sizeof p, "%s/audio", root);
    MKDIR(p);
    snprintf(p, sizeof p, "%s/audio/kits", root);
    MKDIR(p);
    snprintf(p, sizeof p, "%s/audio/b.wav", root);
    put_file(p, "0123456789");
    snprintf(p, sizeof p, "%s/audio/a.wav", root);
    put_file(p, "abc");
    snprintf(p, sizeof p, "%s/audio/.hidden", root);
    put_file(p, "x");
    snprintf(p, sizeof p, "%s/secret.txt", root);
    put_file(p, "outside");
    snprintf(p, sizeof p, "%s/code", root);
    MKDIR(p);
    snprintf(p, sizeof p, "%s/code/cart", root);
    MKDIR(p);
    snprintf(p, sizeof p, "%s/code/cart/main.lua", root);
    put_file(p, "print(1)");
    snprintf(p, sizeof p, "%s/code/other", root);
    MKDIR(p);
    snprintf(p, sizeof p, "%s/code/other/x.lua", root);
    put_file(p, "other cart");

    printf("rfm1_host_test: %s\n", root);
    check(!strcmp(fm1core_fantasy(), "needs=fs1;wants=ain1;folders=audio:r,code:r,data:rw"),
          "fm1core_fantasy: the manifest's line");
    check(run(FS_STAT, "/audio/a.wav", 0, rec, 16) == FS_ENOFOLDER, "no folder yet: FS_ENOFOLDER");

    c0 = rfm1_fs_changed();
    fm1core_fs_root(root);
    check(rfm1_fs_changed() != c0, "fs_root moves fs_changed");

    /* the sandbox */
    check(run(FS_READ, "/secret.txt", 0, buf, 64) == FS_EACCES, "outside audio / code / data: FS_EACCES");
    check(run(FS_READ, "/audio/../secret.txt", 0, buf, 64) == FS_EACCES, "\"..\": FS_EACCES");
    check(run(FS_READ, "/audio/./a.wav", 0, buf, 64) == FS_EACCES, "\".\": FS_EACCES");
    check(run(FS_READ, "/audio//a.wav", 0, buf, 64) == FS_EACCES, "an empty part: FS_EACCES");
    check(run(FS_READ, "/audio\\..\\secret.txt", 0, buf, 64) == FS_EACCES, "a backslash: FS_EACCES");
    check(run(FS_READ, "/audio/C:x", 0, buf, 64) == FS_EACCES, "a colon (a drive): FS_EACCES");
    check(run(FS_READ, "audio/a.wav", 0, buf, 64) == FS_ENOENT, "not absolute: FS_ENOENT");
    check(run(FS_WRITE, "/audio/new.wav", -1, "zz", 2) == FS_EACCES, "a write to /audio: FS_EACCES");
    check(run(FS_MKDIR, "/code/dir", 0, NULL, 0) == FS_EACCES, "a folder made in /code: FS_EACCES");
    check(run(FS_READ, "/code/x.lua", 0, buf, 64) == FS_ENOENT, "/code is the cart's own: another cart's file is not there");

    /* asynchronous: an id, pending until the IO thread is done, the result once */
    id = rfm1_fs_request(FS_READ, "/audio/b.wav", 12, 2, buf, 4);
    check(id > 0, "a request gives an id");
    for (r = FS_PENDING; r == FS_PENDING;)
        r = rfm1_fs_poll(id);
    check(r == 4 && !memcmp(buf, "2345", 4), "READ at offset 2: 4 bytes, \"2345\"");
    check(rfm1_fs_poll(id) == FS_ENOENT, "a finished id is unknown afterwards");
    check(run(FS_READ, "/audio/b.wav", 10, buf, 64) == 0, "READ at the end: 0");
    check(run(FS_READ, "/audio/none.wav", 0, buf, 64) == FS_ENOENT, "READ of a missing file: FS_ENOENT");

    /* STAT */
    memset(rec, 0xEE, sizeof rec);
    r = run(FS_STAT, "/audio/b.wav", 0, rec, 16);
    check(r == 16 && rec[0] == 10 && rec[1] == 0 && rec[4] == 0 && rec[12] == 0, "STAT a file: 16, size 10, not a folder");
    r = run(FS_STAT, "/audio/kits", 0, rec, 16);
    check(r == 16 && rec[12] == 1, "STAT a folder: is_dir 1");

    /* LIST: sorted by name, the hidden file left out; from an offset; never split */
    memset(buf, 0, sizeof buf);
    r = run(FS_LIST, "/audio", 0, buf, (int32_t)sizeof buf);
    check(r == 3 && buf[0] == 0 && buf[1] == 5 && !memcmp(buf + 2, "a.wav", 5) && !memcmp(buf + 9, "b.wav", 5) &&
              buf[14] == 1 && !memcmp(buf + 16, "kits", 4),
          "LIST /audio: a.wav, b.wav, kits/ (sorted, .hidden left out)");
    r = run(FS_LIST, "/audio", 2, buf, (int32_t)sizeof buf);
    check(r == 1 && buf[0] == 1 && !memcmp(buf + 2, "kits", 4), "LIST from entry 2: kits/");
    r = run(FS_LIST, "/audio", 0, buf, 10);
    check(r == 1, "LIST into 10 bytes: one entry, never split");
    r = run(FS_LIST, "/audio", 3, buf, (int32_t)sizeof buf);
    check(r == 0, "LIST past the end: 0");
    r = run(FS_LIST, "/code", 0, buf, (int32_t)sizeof buf);
    check(r == 1 && !memcmp(buf + 2, "main.lua", 8), "LIST /code: the cart's own code/cart folder");

    /* /data: the cart's own, made on the first write */
    check(run(FS_WRITE, "/data/take.raw", -1, "hello world", 11) == 11, "WRITE (truncate) into /data: 11");
    snprintf(p, sizeof p, "%s/data/cart/take.raw", root);
    {
        FILE *f = fopen(p, "rb");
        check(f != NULL, "  ... it is <root>/data/cart/take.raw");
        if (f)
            fclose(f);
    }
    check(run(FS_WRITE, "/data/take.raw", 6, "WORLD", 5) == 5, "WRITE at offset 6: 5");
    r = run(FS_READ, "/data/take.raw", 0, buf, 64);
    check(r == 11 && !memcmp(buf, "hello WORLD", 11), "READ it back: \"hello WORLD\"");
    check(run(FS_WRITE, "/data/take.raw", -1, "x", 1) == 1 && run(FS_READ, "/data/take.raw", 0, buf, 64) == 1,
          "WRITE -1 truncates");
    check(run(FS_MKDIR, "/data", 0, NULL, 0) == FS_EACCES && run(FS_DELETE, "/data/", 0, NULL, 0) == FS_EACCES,
          "/data itself is the host's: MKDIR or DELETE of it FS_EACCES (as the browser host)");
    check(run(FS_MKDIR, "/data/projects", 0, NULL, 0) == 0, "MKDIR /data/projects");
    check(run(FS_MKDIR, "/data/projects", 0, NULL, 0) == 0, "MKDIR again: 0 (it is there)");
    check(run(FS_WRITE, "/data/projects/p1.ecp", -1, "p", 1) == 1, "a file in it");
    check(run(FS_DELETE, "/data/projects", 0, NULL, 0) == FS_EIO, "DELETE a folder that is not empty: FS_EIO");
    check(run(FS_DELETE, "/data/projects/p1.ecp", 0, NULL, 0) == 0 && run(FS_DELETE, "/data/projects", 0, NULL, 0) == 0,
          "DELETE the file, then the empty folder");
    check(run(FS_DELETE, "/data/none", 0, NULL, 0) == FS_ENOENT, "DELETE a missing file: FS_ENOENT");

    /* cancel: the buffer is never written, the poll says FS_ECANCELED once */
    memset(buf, 'Q', 16);
    id = rfm1_fs_request(FS_READ, "/audio/b.wav", 12, 0, buf, 10);
    rfm1_fs_cancel(id);
    sleep_ms(50);
    r = rfm1_fs_poll(id);
    check(r == FS_ECANCELED && buf[0] == 'Q', "cancel: FS_ECANCELED, the buffer untouched");

    /* at most 32 in flight */
    {
        int32_t ids[40];
        int k, busy = 0, n = 0;
        for (k = 0; k < 40; k++) {
            ids[k] = rfm1_fs_request(FS_STAT, "/audio/a.wav", 12, 0, rec, 16);
            if (ids[k] == FS_EBUSY)
                busy++;
            else if (ids[k] > 0)
                n++;
        }
        check(n == FS_MAX_INFLIGHT && busy == 40 - FS_MAX_INFLIGHT, "33rd request in flight: FS_EBUSY");
        for (k = 0; k < 40; k++)
            if (ids[k] > 0)
                while (rfm1_fs_poll(ids[k]) == FS_PENDING)
                    sleep_ms(1);
    }

    /* the folder taken away (the host unloading the module): FS_ENOFOLDER, the IO thread stopped */
    c0 = rfm1_fs_changed();
    fm1core_fs_root(NULL);
    check(rfm1_fs_changed() != c0 && run(FS_STAT, "/audio/a.wav", 0, rec, 16) == FS_ENOFOLDER,
          "fs_root(NULL): FS_ENOFOLDER again, fs_changed moved");

    rm_tree(root);
    printf("rfm1_host_test: %s\n", fails ? "FAIL" : "ok");
    return fails ? 1 : 0;
}
