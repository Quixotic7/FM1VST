// SPDX-License-Identifier: GPL-3.0-only
// Core modules: scan, probe, load a per-instance copy (see cores.h for why the copy exists).
#include "cores.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>
#else
#include <dlfcn.h>
#include <pwd.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <random>
#include <system_error>

namespace fs = std::filesystem;

// Paths are UTF-8 std::strings everywhere in the engine. On Windows std::filesystem's narrow strings are the ANSI
// code page, so every conversion goes through u8path / u8string.
static fs::path P(const std::string &s) { return fs::u8path(s); }
static std::string S(const fs::path &p)
{
#if defined(__cpp_char8_t)
    const auto u = p.u8string();
    return std::string(u.begin(), u.end());
#else
    return p.u8string();
#endif
}

// ---- the module loader, per platform: open (no symbol binding across modules), symbol, close
#ifdef _WIN32
static std::wstring wide(const std::string &s)
{
    if (s.empty())
        return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w((size_t)n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}
static std::string narrow(const wchar_t *w)
{
    if (!w || !*w)
        return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    std::string s((size_t)(n > 0 ? n - 1 : 0), '\0');
    if (n > 1)
        WideCharToMultiByte(CP_UTF8, 0, w, -1, &s[0], n, nullptr, nullptr);
    return s;
}
static void *mod_open(const std::string &path, std::string *why)
{
    // (anything the module links is looked for in its own folder first: LOAD_WITH_ALTERED_SEARCH_PATH)
    HMODULE h = LoadLibraryExW(wide(path).c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!h && why) {
        const DWORD e = GetLastError();
        wchar_t *msg = nullptr;
        FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                       nullptr, e, 0, (LPWSTR)&msg, 0, nullptr);
        std::string m = narrow(msg);
        if (msg)
            LocalFree(msg);
        while (!m.empty() && (m.back() == '\n' || m.back() == '\r' || m.back() == ' ' || m.back() == '.'))
            m.pop_back();
        *why = m.empty() ? "LoadLibrary failed (" + std::to_string(e) + ")" : m;
    }
    return (void *)h;
}
static void *mod_sym(void *h, const char *name) { return (void *)GetProcAddress((HMODULE)h, name); }
static void mod_close(void *h) { FreeLibrary((HMODULE)h); }
#else
static void *mod_open(const std::string &path, std::string *why)
{
    void *h = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!h && why) {
        const char *e = dlerror();
        *why = e ? e : "dlopen failed";
    }
    return h;
}
static void *mod_sym(void *h, const char *name) { return dlsym(h, name); }
static void mod_close(void *h) { dlclose(h); }
#endif

// An AddressSanitizer build keeps every module it opened mapped: on macOS ASan does not forget an unloaded image's
// globals, so the next module dyld maps at the same address (the per-instance copy of a core just closed) trips
// false global-buffer-overflow reports in __asan_register_globals and on its own globals. Each load is its own
// copy (a new file), so keeping them costs only memory. Every other build closes them.
#if defined(__has_feature)
#if __has_feature(address_sanitizer)
#define FM1_KEEP_MODULES 1
#endif
#endif
static void unload(void *h)
{
#ifdef FM1_KEEP_MODULES
    (void)h;
#else
    mod_close(h);
#endif
}

#ifdef _WIN32
// a known folder (FOLDERID_RoamingAppData, FOLDERID_LocalAppData, ..), UTF-8; "" if unknown
static std::string known_folder(REFKNOWNFOLDERID id)
{
    PWSTR w = nullptr;
    std::string out;
    if (SUCCEEDED(SHGetKnownFolderPath(id, KF_FLAG_CREATE, nullptr, &w)))
        out = narrow(w);
    if (w)
        CoTaskMemFree(w);
    return out;
}
#else
static std::string home_dir()
{
    const char *h = std::getenv("HOME");
    if (h && *h)
        return h;
    const struct passwd *pw = getpwuid(getuid());
    return pw && pw->pw_dir ? pw->pw_dir : "";
}
#endif

// FM1EMU_HOME (when set and not empty) relocates everything: it stands for ~/Library/Application Support (the
// data: <FM1EMU_HOME>/fm1emu/...) and <FM1EMU_HOME>/Caches for ~/Library/Caches. Tests set it to a scratch folder.
static std::string emu_home_override()
{
    const char *h = std::getenv("FM1EMU_HOME");
    return h && *h ? h : "";
}

std::string CoreLoader::app_support_dir()
{
    const std::string o = emu_home_override();
    if (!o.empty())
        return o;
#ifdef _WIN32
    return known_folder(FOLDERID_RoamingAppData);   // %APPDATA%
#else
    const std::string home = home_dir();
    return home.empty() ? "" : S(P(home) / "Library" / "Application Support");
#endif
}

std::string CoreLoader::caches_dir()
{
    const std::string o = emu_home_override();
    if (!o.empty())
        return S(P(o) / "Caches");
#ifdef _WIN32
    const std::string local = known_folder(FOLDERID_LocalAppData);   // %LOCALAPPDATA%
    return S(local.empty() ? fs::temp_directory_path() : P(local));
#else
    const std::string home = home_dir();
    return S(home.empty() ? fs::temp_directory_path() : P(home) / "Library" / "Caches");
#endif
}

std::string CoreLoader::shared_folder_default()
{
    const std::string o = emu_home_override();
    if (!o.empty())
        return S(P(o) / "RemoteFM1");
#ifdef _WIN32
    const std::string docs = known_folder(FOLDERID_Documents);
    return docs.empty() ? "" : S(P(docs) / "RemoteFM1");
#else
    const std::string home = home_dir();
    return home.empty() ? "" : S(P(home) / "Music" / "RemoteFM1");
#endif
}

std::string CoreLoader::default_user_dir()
{
    const std::string base = app_support_dir();
    if (base.empty())
        return "";
    const fs::path p = P(base) / "fm1emu" / "cores";
    std::error_code ec;
    fs::create_directories(p, ec);
    return S(p);
}

std::string CoreLoader::instances_dir()
{
    return S(P(caches_dir()) / "fm1emu" / "instances");
}

static const fm1core_t *open_core(const std::string &path, void **handle, std::string *error)
{
    std::string why;
    void *h = mod_open(path, error ? &why : nullptr);
    if (!h) {
        if (error)
            *error = path + ": " + why;
        return nullptr;
    }
    auto get = reinterpret_cast<fm1core_get_fn>(mod_sym(h, FM1CORE_SYMBOL));
    if (!get) {
        if (error)
            *error = path + ": no " FM1CORE_SYMBOL " (not a core module)";
        unload(h);
        return nullptr;
    }
    // this host's ABI, else an older one it still loads (ABI 5: ABI 6's descriptor without credits, fm1core.h)
    const fm1core_t *c = nullptr;
    for (uint32_t v = FM1CORE_ABI; v >= FM1CORE_ABI_MIN && !c; v--) {
        c = get(v);
        if (c && c->abi_version != v)
            c = nullptr;
    }
    if (!c) {
        // which ABI it was built for (asking an older module for its own ABI only returns a pointer: nothing runs)
        uint32_t built = 0;
        for (uint32_t v = 1; v < 64 && !built; v++)
            if ((v < FM1CORE_ABI_MIN || v > FM1CORE_ABI) && get(v))
                built = v;
        if (error)
            *error = path + ": " + (built ? "a core for ABI " + std::to_string(built) : std::string("a core for another ABI")) +
                     "; this host loads ABI " + std::to_string(FM1CORE_ABI_MIN) + ".." + std::to_string(FM1CORE_ABI) +
                     " cores only (rebuild the core against this FM1VST's core-api/fm1core.h)";
        unload(h);
        return nullptr;
    }
    *handle = h;
    return c;
}

static std::string str(const char *s) { return s ? s : ""; }

// "needs=fs1;wants=ain1;folders=audio:r,data:rw" (fm1core.h FM1CORE_FANTASY_SYMBOL)
void CoreLoader::parse_fantasy(const std::string &m, CoreInfo &out)
{
    out.fantasy = true;
    size_t i = 0;
    while (i < m.size()) {
        size_t j = m.find(';', i);
        if (j == std::string::npos)
            j = m.size();
        const std::string kv = m.substr(i, j - i);
        const size_t eq = kv.find('=');
        if (eq != std::string::npos) {
            const std::string k = kv.substr(0, eq), v = kv.substr(eq + 1);
            if (k == "needs")
                out.fantasy_needs = v;
            else if (k == "wants")
                out.fantasy_wants = v;
            else if (k == "folders")
                out.fantasy_folders = v;
        }
        i = j + 1;
    }
}

static bool in_csv(const std::string &list, const std::string &item)
{
    size_t i = 0;
    while (i < list.size()) {
        size_t j = list.find(',', i);
        if (j == std::string::npos)
            j = list.size();
        if (j - i == item.size() && list.compare(i, j - i, item) == 0)
            return true;
        i = j + 1;
    }
    return false;
}

bool CoreInfo::uses(const std::string &cap) const
{
    return in_csv(fantasy_needs, cap) || in_csv(fantasy_wants, cap);
}

bool CoreLoader::probe(const std::string &path, CoreInfo &out, std::string *error)
{
    void *h = nullptr;
    const fm1core_t *c = open_core(path, &h, error);
    if (!c)
        return false;
    out.path = path;
    out.id = str(c->id);
    out.name = str(c->name);
    out.version = str(c->version);
    out.source_url = str(c->source_url);
    out.family = str(c->family);
    out.license = str(c->license);
    out.gated = str(c->gated);
    out.credits = str(fm1core_credits(c));
    out.abi = c->abi_version;
    out.flash_size = c->flash_size;
    // a Fantasy CFW built natively (fm1core.h FM1CORE_FANTASY_SYMBOL): its manifest's needs, wants and folders
    if (auto f = reinterpret_cast<fm1core_fantasy_fn>(mod_sym(h, FM1CORE_FANTASY_SYMBOL)))
        if (const char *m = f())
            CoreLoader::parse_fantasy(m, out);
    unload(h);                   // nothing was initialised: no shutdown needed
    return true;
}

std::vector<CoreInfo> CoreLoader::scan(const std::vector<std::string> &dirs, std::vector<std::string> *errors)
{
    std::vector<CoreInfo> found;
    for (const std::string &d : dirs) {
        std::error_code ec;
        if (d.empty() || !fs::is_directory(P(d), ec))
            continue;
        std::vector<fs::path> files;
        for (const auto &e : fs::directory_iterator(P(d), ec))
            if (e.path().extension() == FM1CORE_SUFFIX && (e.is_regular_file(ec) || e.is_symlink(ec)))
                files.push_back(e.path());
        std::sort(files.begin(), files.end());
        for (const fs::path &f : files) {
            CoreInfo info;
            std::string err;
            if (probe(S(f), info, &err))
                found.push_back(info);
            else if (errors)
                errors->push_back(err);
        }
    }
    return found;
}

std::unique_ptr<LoadedCore> CoreLoader::load(const std::string &path, std::string *error)
{
    std::error_code ec;
    if (!fs::is_regular_file(P(path), ec)) {
        if (error)
            *error = path + ": no such module";
        return nullptr;
    }
    // a random (version 4) UUID names the instance's folder
    static const char hex[] = "0123456789abcdef";
    std::random_device rd;
    std::mt19937_64 rng(((uint64_t)rd() << 32) ^ (uint64_t)rd() ^ (uint64_t)(uintptr_t)&ec);
    uint8_t b[16];
    for (int i = 0; i < 16; i += 8) {
        const uint64_t r = rng();
        for (int k = 0; k < 8; k++)
            b[i + k] = (uint8_t)(r >> (8 * k));
    }
    b[6] = (uint8_t)((b[6] & 0x0F) | 0x40);
    b[8] = (uint8_t)((b[8] & 0x3F) | 0x80);
    std::string us;
    for (int i = 0; i < 16; i++) {
        if (i == 4 || i == 6 || i == 8 || i == 10)
            us += '-';
        us += hex[b[i] >> 4];
        us += hex[b[i] & 15];
    }
    const fs::path dir = P(instances_dir()) / us;
    const fs::path copy = dir / P(path).filename();
    fs::create_directories(dir, ec);
    if (ec || !fs::copy_file(P(path), copy, fs::copy_options::overwrite_existing, ec) || ec) {
        if (error)
            *error = path + ": cannot copy to " + S(copy) + ": " + ec.message();
        fs::remove_all(dir, ec);
        return nullptr;
    }
    void *h = nullptr;
    const fm1core_t *c = open_core(S(copy), &h, error);
    if (!c) {
        fs::remove_all(dir, ec);
        return nullptr;
    }
    std::unique_ptr<LoadedCore> lc(new LoadedCore());
    lc->handle_ = h;
    lc->core_ = c;
    lc->source_ = path;
    lc->copy_ = S(copy);
    lc->dir_ = S(dir);
    return lc;
}

LoadedCore::~LoadedCore()
{
    if (core_ && core_->shutdown)
        core_->shutdown();
    core_ = nullptr;
    // a Fantasy CFW's file API runs a thread inside the module (core-glue/common/rfm1_host.c): stopped before the
    // module is unloaded
    if (handle_)
        if (auto root = reinterpret_cast<fm1core_fs_root_fn>(mod_sym(handle_, FM1CORE_FS_ROOT_SYMBOL)))
            root(nullptr);
    if (handle_)
        unload(handle_);
    std::error_code ec;
    if (!copy_.empty())
        fs::remove(P(copy_), ec);
    if (!dir_.empty())
        fs::remove(P(dir_), ec);
}

void *LoadedCore::symbol(const char *name) const { return handle_ && name ? mod_sym(handle_, name) : nullptr; }
