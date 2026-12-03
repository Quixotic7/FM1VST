// SPDX-License-Identifier: GPL-3.0-only
// .rfm1 firmwares' catalog and your own files (Rfm1Catalog.h).
#include "Rfm1Catalog.h"

#include "cores.h"

#include <algorithm>

namespace rfm1cat {

using juce::String;

hub::Entry Entry::hubEntry() const
{
    hub::Entry e;
    e.id = id, e.name = name, e.version = version, e.pkg = url, e.sha256 = sha256, e.author = author;
    e.what = what, e.editor = editor, e.beta = beta;
    return e;
}

const Entry *Catalog::find(const String &id) const
{
    for (const Entry &e : firmwares)
        if (e.id == id)
            return &e;
    return nullptr;
}

const Entry *Catalog::findSha(const String &sha256) const
{
    for (const Entry &e : firmwares)
        if (e.sha256 == sha256.toLowerCase())
            return &e;
    return nullptr;
}

static String envOr(const char *name, const String &fallback)
{
    const String v = juce::SystemStats::getEnvironmentVariable(name, {});
    return v.isNotEmpty() ? v : fallback;
}

String releaseBase()
{
    String b = envOr("FM1VST_RFM1_RELEASE", "https://github.com/Quixotic7/RemoteFM1FW/releases/download/current/");
    return b.endsWithChar('/') ? b : b + "/";
}

String metaUrl()
{
    return envOr("FM1VST_RFM1_CATALOG", "https://raw.githubusercontent.com/Quixotic7/RemoteFM1FW/main/catalog/catalog.json");
}

juce::File dir()
{
    return juce::File(String::fromUTF8(CoreLoader::app_support_dir().c_str())).getChildFile("fm1emu").getChildFile("rfm1");
}
juce::File userDir() { return dir().getChildFile("user"); }

bool parse(const String &sums, const String &meta, Catalog &out)
{
    out.firmwares.clear();
    const juce::var m = juce::JSON::parse(meta);
    const juce::var cards = m.getProperty("firmwares", juce::var());
    juce::StringArray lines;
    lines.addLines(sums);
    for (const String &raw : lines) {
        const String line = raw.trim();
        const String sha = line.upToFirstOccurrenceOf(" ", false, false).toLowerCase();
        String name = line.fromFirstOccurrenceOf(" ", false, false).trim();
        if (name.startsWithChar('*'))            // ("<sha> *<file>": binary mode)
            name = name.substring(1);
        if (sha.length() != 64 || !sha.containsOnly("0123456789abcdef") || !name.endsWithIgnoreCase(".rfm1"))
            continue;
        Entry e;
        e.file = name;
        e.sha256 = sha;
        e.url = releaseBase() + juce::URL::addEscapeChars(name, false);
        const String stem = name.dropLastCharacters(5);
        // the format's ids are [a-z0-9_]: the first '-' ends the id, the rest is the version
        e.id = stem.upToFirstOccurrenceOf("-", false, false);
        e.version = stem.fromFirstOccurrenceOf("-", false, false);
        e.name = e.id;
        const juce::var c = cards.getProperty(juce::Identifier(e.id.isNotEmpty() ? e.id : String("_")), juce::var());
        if (c.isObject()) {
            e.author = c.getProperty("author", "").toString();
            e.category = c.getProperty("category", "").toString();
            e.tag = c.getProperty("tag", "").toString();
            e.what = c.getProperty("what", "").toString();
            e.editor = c.getProperty("editor", "").toString();
            e.beta = (bool)c.getProperty("beta", false);
            e.fantasy = (bool)c.getProperty("virtual", false);
            if (c.hasProperty("name"))
                e.name = c.getProperty("name", e.id).toString();
        }
        out.firmwares.push_back(std::move(e));
    }
    return !out.firmwares.empty();
}

static juce::File sumsFile() { return dir().getChildFile("SHA256SUMS"); }
static juce::File metaFile() { return dir().getChildFile("catalog.json"); }

Catalog cached()
{
    Catalog c;
    if (sumsFile().existsAsFile() && parse(sumsFile().loadFileAsString(), metaFile().loadFileAsString(), c))
        c.origin = "cache";
    return c;
}

// ---- the manifest: the module's custom section "rfm1" (docs/RFM1-FORMAT.md 4)
static bool leb(const juce::uint8 *p, size_t n, size_t &at, juce::uint32 &v)
{
    juce::uint32 r = 0;
    for (int shift = 0; at < n && shift < 35; shift += 7) {
        const juce::uint8 b = p[at++];
        r |= (juce::uint32)(b & 0x7F) << shift;
        if (!(b & 0x80)) {
            v = r;
            return true;
        }
    }
    return false;
}

bool readManifest(const juce::File &f, Entry &out)
{
    juce::MemoryBlock mb;
    if (!f.loadFileAsData(mb) || mb.getSize() < 8)
        return false;
    const auto *p = (const juce::uint8 *)mb.getData();
    const size_t n = mb.getSize();
    static const juce::uint8 magic[8] = {0, 'a', 's', 'm', 1, 0, 0, 0};
    if (std::memcmp(p, magic, 8))
        return false;
    size_t at = 8;
    while (at < n) {
        const juce::uint8 id = p[at++];
        juce::uint32 sz = 0, nl = 0;
        if (!leb(p, n, at, sz) || at + sz > n)
            return false;
        const size_t end = at + sz;
        size_t nameAt = at;
        if (id == 0 && leb(p, n, nameAt, nl) && nameAt + nl <= end && nl == 4 && !std::memcmp(p + nameAt, "rfm1", 4)) {
            const String json = String::fromUTF8((const char *)p + nameAt + nl, (int)(end - (nameAt + nl)));
            const juce::var m = juce::JSON::parse(json);
            if (!m.isObject())
                return false;
            out.id = m.getProperty("id", "").toString();
            out.name = m.getProperty("name", out.id).toString();
            out.version = m.getProperty("version", "").toString();
            out.fantasy = (bool)m.getProperty("virtual", false);
            if (const juce::Array<juce::var> *a = m.getProperty("authors", juce::var()).getArray())
                if (!a->isEmpty())
                    out.author = (*a)[0].toString();
            out.sha256 = hub::sha256Hex(mb.getData(), mb.getSize());
            out.file = f.getFileName();
            out.local = f;
            return out.id.isNotEmpty();
        }
        at = end;
    }
    return false;
}

std::vector<Entry> userFiles()
{
    std::vector<Entry> out;
    for (const juce::File &f : userDir().findChildFiles(juce::File::findFiles, false, "*.rfm1")) {
        Entry e;
        if (readManifest(f, e)) {
            e.category = "Other";
            e.tag = "your file";
            out.push_back(std::move(e));
        }
    }
    std::sort(out.begin(), out.end(), [](const Entry &a, const Entry &b) { return a.file < b.file; });
    return out;
}

juce::File addUserFile(const juce::File &f, String &error)
{
    Entry e;
    if (!readManifest(f, e)) {
        error = f.getFileName() + " is not an .rfm1 firmware (no rfm1 manifest)";
        return {};
    }
    userDir().createDirectory();
    const juce::File dst = userDir().getChildFile(juce::File::createLegalFileName(e.id + "-" + e.version) + ".rfm1");
    if (dst != f && !f.copyFileTo(dst)) {
        error = "cannot copy into " + userDir().getFullPathName();
        return {};
    }
    return dst;
}

// ---- the service
Service::Service() : juce::Thread("FM1VST rfm1 catalog") { startThread(); }

Service::~Service()
{
    alive_->store(false);
    signalThreadShouldExit();
    wake_.signal();
    stopThread(20000);
}

Catalog Service::catalog() const
{
    Catalog c;
    {
        std::lock_guard<std::mutex> l(m_);
        if (live_)
            c = *live_;
    }
    if (c.firmwares.empty())
        c = cached();
    for (Entry &e : userFiles())
        c.firmwares.push_back(std::move(e));
    return c;
}

void Service::refresh(bool force)
{
    {
        std::lock_guard<std::mutex> l(m_);
        if (!force && live_ && juce::Time::getMillisecondCounter() - liveAt_ < 10u * 60u * 1000u)
            return;
    }
    want_.store(true);
    wake_.signal();
}

String Service::lastError() const
{
    std::lock_guard<std::mutex> l(m_);
    return error_;
}

static bool fetchText(const String &url, String &out, String &error, int timeoutMs)
{
    const juce::URL u(url);
    if (u.isLocalFile()) {
        const juce::File f = u.getLocalFile();
        if (!f.existsAsFile()) {
            error = url + ": no such file";
            return false;
        }
        out = f.loadFileAsString();
        return true;
    }
    int status = 0;
    std::unique_ptr<juce::InputStream> in(u.createInputStream(
        juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress).withConnectionTimeoutMs(timeoutMs)
            .withNumRedirectsToFollow(5).withStatusCode(&status)));
    if (!in || (status != 0 && status != 200)) {
        error = url + ": " + (in ? "HTTP " + String(status) : String("no connection"));
        return false;
    }
    out = in->readEntireStreamAsString();
    return true;
}

bool Service::fetchNow(Catalog &out, String *error, int timeoutMs)
{
    String sums, meta, err;
    if (!fetchText(releaseBase() + "SHA256SUMS", sums, err, timeoutMs)) {
        if (error)
            *error = err;
        return false;
    }
    if (!fetchText(metaUrl(), meta, err, timeoutMs))
        meta = metaFile().loadFileAsString();    // (the cards are extras: the cached ones, or none)
    if (!parse(sums, meta, out)) {
        if (error)
            *error = "the release's SHA256SUMS lists no .rfm1";
        return false;
    }
    out.origin = "live";
    dir().createDirectory();
    sumsFile().replaceWithText(sums);
    if (meta.isNotEmpty())
        metaFile().replaceWithText(meta);
    return true;
}

void Service::run()
{
    while (!threadShouldExit()) {
        wake_.wait(-1);
        if (threadShouldExit())
            break;
        if (!want_.exchange(false))
            continue;
        busy_.store(true);
        auto alive = alive_;
        juce::MessageManager::callAsync([this, alive] { if (alive->load()) sendChangeMessage(); });
        Catalog c;
        String err;
        const bool ok = fetchNow(c, &err);
        {
            std::lock_guard<std::mutex> l(m_);
            if (ok) {
                live_ = std::move(c);
                liveAt_ = juce::Time::getMillisecondCounter();
                error_.clear();
            } else {
                error_ = err;
            }
        }
        busy_.store(false);
        juce::MessageManager::callAsync([this, alive] { if (alive->load()) sendChangeMessage(); });
    }
}

}   // namespace rfm1cat
