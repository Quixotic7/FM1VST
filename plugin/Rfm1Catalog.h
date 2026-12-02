// SPDX-License-Identifier: GPL-3.0-only
// .rfm1 firmwares for the plugin's .rfm1 engine (core-glue/rfm1): where they come from.
//
// THE CATALOG  RemoteFM1FW's release (https://github.com/Quixotic7/RemoteFM1FW/releases/tag/current): its SHA256SUMS
//              lists every file ("<sha256>  <id>-<version>.rfm1"), so no GitHub API is needed; the repository's
//              catalog/catalog.json adds each id's card (author, category, tag, what, editor, beta, virtual). Fetched
//              off the audio and message threads at most every 10 minutes and cached (dir()/SHA256SUMS,
//              dir()/catalog.json); offline, the cache. FM1VST_RFM1_RELEASE / FM1VST_RFM1_CATALOG override the two
//              URLs (tests: file:// fixtures).
// THE FILES    downloaded with the Hub's service (hub::Service::fetch: the SHA-256 checked, kept in the package cache
//              by id, version and SHA-256), so a project reopened offline still finds its cart.
// YOUR OWN     every .rfm1 in userDir() (Open .rfm1... copies a file there), read from its own manifest.
#pragma once
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

#include "Hub.h"

namespace rfm1cat {

struct Entry {
    juce::String id, name, version;       // the file's (the catalog's: from its name; your own: its manifest)
    juce::String file;                    // "felucca-1.8.4.rfm1"
    juce::String url;                     // the release's download URL ("" your own)
    juce::String sha256;                  // lower-case hex
    juce::String author, category, tag, what, editor;
    bool fantasy = false;                 // "virtual": a Fantasy CFW (docs/VIRTUAL-CARTS.md)
    bool beta = false;
    juce::File local;                     // your own file ({} for the catalog's)
    hub::Entry hubEntry() const;          // for hub::Service::fetch (pkg = url)
};

struct Catalog {
    juce::String origin;                  // "live", "cache" or "" (none)
    std::vector<Entry> firmwares;         // the release's, then your own
    const Entry *find(const juce::String &id) const;     // (the release's first)
    const Entry *findSha(const juce::String &sha256) const;
};

juce::String releaseBase();               // FM1VST_RFM1_RELEASE, else the release "current"'s download URL, "/" ended
juce::String metaUrl();                   // FM1VST_RFM1_CATALOG, else catalog/catalog.json on main
juce::File dir();                         // <fm1emu home>/rfm1
juce::File userDir();                     // dir()/user: your own .rfm1 files

// SHA256SUMS' text and catalog.json's (may be empty) into out's firmwares; false when the sums list nothing
bool parse(const juce::String &sums, const juce::String &meta, Catalog &out);
Catalog cached();                         // from dir()'s copies (origin "cache"), empty when there are none
std::vector<Entry> userFiles();           // userDir()'s .rfm1 files, read from their manifests

// an .rfm1's manifest (the custom section "rfm1"): id, name, version, virtual, the first author; false if not one
bool readManifest(const juce::File &f, Entry &out);
// a file of the user's: checked (a manifest), copied into userDir() (named by id and version); the copy, or {} and why
juce::File addUserFile(const juce::File &f, juce::String &error);

// The catalog off the audio and message threads (one per process: juce::SharedResourcePointer<rfm1cat::Service>);
// changes are broadcast on the message thread. Downloads go through hub::Service.
class Service : public juce::ChangeBroadcaster, private juce::Thread {
public:
    Service();
    ~Service() override;
    Catalog catalog() const;              // the live one, else the cache; your own files appended (rescanned)
    void refresh(bool force = false);     // at most every 10 minutes unless forced; returns at once
    bool refreshing() const { return busy_.load(); }
    juce::String lastError() const;
    static bool fetchNow(Catalog &out, juce::String *error, int timeoutMs = 15000);   // (blocking: the worker, tests)

private:
    void run() override;
    mutable std::mutex m_;
    std::optional<Catalog> live_;
    juce::uint32 liveAt_ = 0;
    juce::String error_;
    std::atomic<bool> busy_{false}, want_{false};
    juce::WaitableEvent wake_;
    std::shared_ptr<std::atomic<bool>> alive_ = std::make_shared<std::atomic<bool>>(true);   // (the async callbacks)
};

}   // namespace rfm1cat
