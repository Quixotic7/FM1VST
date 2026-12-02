// SPDX-License-Identifier: GPL-3.0-only
// Clipboard.h on Windows: an image goes on the clipboard as CF_DIB (24-bit, bottom-up: what every app pastes) and as
// the registered "PNG" format (the given PNG bytes: browsers, Office and image editors prefer it); data under a
// registered format named by its type. The tests' private pasteboards (makeUniquePasteboard) are in-process stores
// here: while one is set (setPasteboardName), writes go to it and never to the system clipboard; read() and
// decode() (JUCE's PNG reader) read them back.
#include "Clipboard.h"

#include <juce_graphics/juce_graphics.h>

#include <map>
#include <mutex>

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
static std::mutex g_mu;
static std::map<std::string, std::map<std::string, std::vector<uint8_t>>> g_private;   // name -> type -> bytes
static std::map<std::string, long> g_private_count;
static int g_next;

static bool put_private(const std::map<std::string, std::vector<uint8_t>> &items)
{
    std::lock_guard<std::mutex> l(g_mu);
    auto it = g_private.find(g_name);
    if (it == g_private.end())
        return false;
    it->second = items;
    g_private_count[g_name]++;
    return true;
}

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
    if (!g_name.empty())                          // (a test's private pasteboard: never the system clipboard)
        return put_private({{"public.png", png}, {"public.tiff", std::vector<uint8_t>(rgb, rgb + (size_t)w * h * 3u)}});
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
    if (!g_name.empty())
        return put_private({{uti, bytes}, {"public.data", bytes}});
    const UINT fmt = RegisterClipboardFormatA(uti);
    if (!fmt || !open_clipboard())
        return false;
    EmptyClipboard();
    const bool ok = put(fmt, global_copy(bytes.data(), bytes.empty() ? 1u : bytes.size()));
    CloseClipboard();
    return ok;
}

std::string makeUniquePasteboard()
{
    std::lock_guard<std::mutex> l(g_mu);
    const std::string name = "fm1vst-private-" + std::to_string(++g_next);
    g_private[name];
    g_private_count[name] = 0;
    return name;
}
void releasePasteboard(const std::string &name)
{
    std::lock_guard<std::mutex> l(g_mu);
    g_private.erase(name);
    g_private_count.erase(name);
}
long changeCount(const std::string &name)
{
    if (name.empty())
        return (long)GetClipboardSequenceNumber();
    std::lock_guard<std::mutex> l(g_mu);
    auto it = g_private_count.find(name);
    return it == g_private_count.end() ? 0 : it->second;
}
std::vector<std::string> types(const std::string &name)
{
    std::vector<std::string> t;
    std::lock_guard<std::mutex> l(g_mu);
    auto it = g_private.find(name);
    if (it != g_private.end())
        for (const auto &kv : it->second)
            t.push_back(kv.first);
    return t;
}
std::vector<uint8_t> read(const std::string &name, const char *uti)
{
    std::lock_guard<std::mutex> l(g_mu);
    auto it = g_private.find(name);
    if (it == g_private.end() || !uti)
        return {};
    auto t = it->second.find(uti);
    return t == it->second.end() ? std::vector<uint8_t>() : t->second;
}
// a PNG's pixels as 8-bit RGB (JUCE's reader; no colour matching: the file's own values)
bool decode(const std::vector<uint8_t> &file, int &w, int &h, std::vector<uint8_t> &rgb, std::string &colourSpace)
{
    if (file.empty())
        return false;
    juce::MemoryInputStream in(file.data(), file.size(), false);
    juce::PNGImageFormat png;
    if (!png.canUnderstand(in))
        return false;
    in.setPosition(0);
    const juce::Image img = png.decodeImage(in);
    if (!img.isValid())
        return false;
    w = img.getWidth();
    h = img.getHeight();
    rgb.resize((size_t)w * h * 3u);
    const juce::Image::BitmapData bd(img, juce::Image::BitmapData::readOnly);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            const juce::Colour c = bd.getPixelColour(x, y);
            uint8_t *d = &rgb[((size_t)y * w + x) * 3u];
            d[0] = c.getRed(), d[1] = c.getGreen(), d[2] = c.getBlue();
        }
    colourSpace = "sRGB";
    return true;
}

}   // namespace fm1clip
