// SPDX-License-Identifier: GPL-3.0-only
// The few POSIX calls the tests use, on Windows: dlopen / dlsym / dlerror (LoadLibrary), setenv / unsetenv
// (_putenv_s), and WIFEXITED / WEXITSTATUS for std::system's result (Windows returns the exit code itself).
#pragma once
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <cstdlib>
#include <string>

// (the POSIX names of the C runtime's io.h: dup, dup2, open, close are there, without the leading underscore)
static inline int mkdir(const char *p, int) { return _mkdir(p); }

#define RTLD_NOW 2
#define RTLD_LOCAL 0
static inline std::string &posix_compat_dlerr()
{
    static std::string e;
    return e;
}
static inline void *dlopen(const char *path, int)
{
    const int n = MultiByteToWideChar(CP_UTF8, 0, path, -1, nullptr, 0);
    std::wstring w(n > 0 ? (size_t)n : 1u, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, path, -1, &w[0], n);
    HMODULE h = LoadLibraryExW(w.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!h)
        posix_compat_dlerr() = std::string(path) + ": LoadLibrary failed (" + std::to_string(GetLastError()) + ")";
    return (void *)h;
}
static inline void *dlsym(void *h, const char *name) { return (void *)GetProcAddress((HMODULE)h, name); }
static inline int dlclose(void *h) { return FreeLibrary((HMODULE)h) ? 0 : -1; }
static inline const char *dlerror() { return posix_compat_dlerr().empty() ? "no such symbol" : posix_compat_dlerr().c_str(); }
static inline int setenv(const char *k, const char *v, int) { return _putenv_s(k, v); }
static inline int unsetenv(const char *k) { return _putenv_s(k, ""); }
#ifndef WIFEXITED
#define WIFEXITED(rc) ((rc) != -1)
#define WEXITSTATUS(rc) (rc)
#endif
#else
#include <dlfcn.h>
#include <sys/wait.h>
#include <unistd.h>
#endif
