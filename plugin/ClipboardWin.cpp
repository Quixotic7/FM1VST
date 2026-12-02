// SPDX-License-Identifier: GPL-3.0-only
// Clipboard.h on Windows: an image goes on the clipboard as CF_DIB (24-bit, bottom-up: what every app pastes) and as
// the registered "PNG" format (the given PNG bytes: browsers, Office and image editors prefer it); data under a
// registered format named by its type. The test-only calls (private pasteboards) have no Windows equivalent: they
// return empty, and the tests that need them are macOS only.
#include "Clipboard.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstring>

namespace fm1clip {

static std::string g_name;

void setPasteboardName(const std::string &name) { g_name = name; }
std::string pasteboardName() { return g_name; }

static HGLOBAL global_copy(const void *p, size_t n)
{
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, n);
    if (!h)
        return nullptr;
    void *d = GlobalLock(h);
    if (!d) {
        GlobalFree(h);
        return nullptr;
    }
    std::memcpy(d, p, n);
    GlobalUnlock(h);
    return h;
}

// (OpenClipboard fails while another app holds it: a few tries)
static bool open_clipboard()
{
    for (int i = 0; i < 10; i++) {
        if (OpenClipboard(nullptr))
            return true;
        Sleep(10);
    }
    return false;
}

static bool put(UINT fmt, HGLOBAL h)
{
    if (!h)
        return false;
    if (!SetClipboardData(fmt, h)) {
        GlobalFree(h);
        return false;
    }
    return true;   // (the clipboard owns it now)
}

bool writeImage(const uint8_t *rgb, int w, int h, const std::vector<uint8_t> &png)
{
    if (!rgb || w <= 0 || h <= 0)
        return false;
    // the DIB: BITMAPINFOHEADER + BGR rows, bottom-up, each padded to 4 bytes
    const size_t stride = ((size_t)w * 3u + 3u) & ~(size_t)3u;
    std::vector<uint8_t> dib(sizeof(BITMAPINFOHEADER) + stride * (size_t)h, 0);
    BITMAPINFOHEADER bi{};
    bi.biSize = sizeof bi;
    bi.biWidth = w;
    bi.biHeight = h;
    bi.biPlanes = 1;
    bi.biBitCount = 24;
    bi.biCompression = BI_RGB;
    bi.biSizeImage = (DWORD)(stride * (size_t)h);
    std::memcpy(dib.data(), &bi, sizeof bi);
    uint8_t *px = dib.data() + sizeof bi;
    for (int y = 0; y < h; y++) {
        const uint8_t *s = rgb + (size_t)y * (size_t)w * 3u;
        uint8_t *d = px + (size_t)(h - 1 - y) * stride;
        for (int x = 0; x < w; x++) {
            d[3 * x] = s[3 * x + 2];
            d[3 * x + 1] = s[3 * x + 1];
            d[3 * x + 2] = s[3 * x];
        }
    }
    if (!open_clipboard())
        return false;
    EmptyClipboard();
    bool ok = put(CF_DIB, global_copy(dib.data(), dib.size()));
    if (!png.empty())
        if (const UINT fmt = RegisterClipboardFormatW(L"PNG"))
            put(fmt, global_copy(png.data(), png.size()));
    CloseClipboard();
    return ok;
}

bool writeData(const std::vector<uint8_t> &bytes, const char *uti)
{
    if (!uti || !*uti)
        return false;
    const UINT fmt = RegisterClipboardFormatA(uti);
    if (!fmt || !open_clipboard())
        return false;
    EmptyClipboard();
    const bool ok = put(fmt, global_copy(bytes.data(), bytes.empty() ? 1u : bytes.size()));
    CloseClipboard();
    return ok;
}

std::string makeUniquePasteboard() { return {}; }
void releasePasteboard(const std::string &) {}
long changeCount(const std::string &) { return (long)GetClipboardSequenceNumber(); }
std::vector<std::string> types(const std::string &) { return {}; }
std::vector<uint8_t> read(const std::string &, const char *) { return {}; }
bool decode(const std::vector<uint8_t> &, int &, int &, std::vector<uint8_t> &, std::string &) { return false; }

}   // namespace fm1clip
