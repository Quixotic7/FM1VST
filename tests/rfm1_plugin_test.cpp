// SPDX-License-Identifier: GPL-3.0-only
// .rfm1 firmwares in the plugin (FM1Processor + the .rfm1 engine, core-glue/rfm1; plugin/Rfm1Catalog.h), headless:
//   (a) your own file: openLocalRfm1(Felucca's .rfm1) boots it on the engine, kept in rfm1cat::userDir(); it draws
//       and a MIDI chord sounds; the cart's buttons name the parameters
//   (b) the state: a new instance restores the cart (by SHA-256, from your files) and its flash
//   (c) a Fantasy CFW cart (Elasticat's .rfm1): the plugin marks it Fantasy and gives it the RemoteFM1 folder
//   (d) the catalog: RemoteFM1FW's SHA256SUMS and catalog.json from a file:// fixture (FM1VST_RFM1_RELEASE /
//       FM1VST_RFM1_CATALOG), the entry picked: downloaded through the Hub's service (SHA-256 checked, cached), booted
//   (e) a bad file: refused, the instance keeps running what it ran
// argv: FELUCCA.rfm1 ELASTICAT.rfm1 EC_TEST_FOLDER
#include <cmath>
#include <cstdio>
#include <string>

#include "Processor.h"

#if JUCE_WINDOWS
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif JUCE_MAC
#include <CoreFoundation/CoreFoundation.h>
#endif

static int fails = 0;
static void check(bool c, const std::string &what)
{
    std::printf("  %s  %s\n", c ? "ok  " : "FAIL", what.c_str());
    std::fflush(stdout);
    fails += !c;
}
static std::string s(const juce::String &x) { return x.toStdString(); }

// the message thread's queue (the services' results come by MessageManager::callAsync)
static void pumpOnce()
{
#if JUCE_WINDOWS
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    Sleep(10);
#elif JUCE_MAC
    CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.02, false);
#else
    juce::Thread::sleep(10);
#endif
}
static bool pump(const std::function<bool()> &done, double seconds)
{
    const double t0 = juce::Time::getMillisecondCounterHiRes();
    while (!done()) {
        if (juce::Time::getMillisecondCounterHiRes() - t0 > seconds * 1000)
            return false;
        pumpOnce();
    }
    return true;
}

struct Host {
    FM1Processor &p;
    double sr;
    int bs;
    juce::AudioBuffer<float> buf;
    double sumsq = 0;
    long long n = 0;
    Host(FM1Processor &proc, double rate = 48000, int block = 480) : p(proc), sr(rate), bs(block), buf(2, block)
    {
        p.setRateAndBufferSizeDetails(rate, block);
        p.prepareToPlay(rate, block);
    }
    // ms of audio; notes held (MIDI note numbers) from the first block, released at the end; the RMS measured
    void run_ms(double ms, std::initializer_list<int> notes = {})
    {
        sumsq = 0, n = 0;
        const int blocks = (int)(ms * sr / 1000.0 / bs) + 1;
        for (int b = 0; b < blocks; b++) {
            juce::MidiBuffer m;
            for (int note : notes) {
                if (b == 0)
                    m.addEvent(juce::MidiMessage::noteOn(1, note, (juce::uint8)100), 0);
                if (b == blocks - 1)
                    m.addEvent(juce::MidiMessage::noteOff(1, note), bs - 1);
            }
            buf.clear();
            p.processBlock(buf, m);
            for (int c = 0; c < 2; c++)
                for (int i = 0; i < bs; i++)
                    sumsq += (double)buf.getSample(c, i) * buf.getSample(c, i), n++;
        }
    }
    double rms() const { return n ? std::sqrt(sumsq / (double)n) : 0; }
};

static bool lcdDrawn(FM1Processor &p)
{
    PanelView v;
    v.seq = 0xFFFFFFFF;
    v.lcdSeq = 0xFFFFFFFF;
    p.getPanelView(v);
    for (size_t i = 1; i < v.lcd.size(); i++)
        if (v.lcd[i] != v.lcd[0])
            return true;
    return false;
}

int main(int argc, char **argv)
{
    if (argc < 4) {
        std::printf("usage: rfm1_plugin_test FELUCCA.rfm1 ELASTICAT.rfm1 EC_TEST_FOLDER\n");
        return 2;
    }
    const juce::File felucca(juce::String::fromUTF8(argv[1])), elasticat(juce::String::fromUTF8(argv[2])),
        ecFolder(juce::String::fromUTF8(argv[3]));
    if (!felucca.existsAsFile() || !elasticat.existsAsFile()) {
        std::printf("rfm1_plugin_test: SKIP: the .rfm1 files are not here (%s, %s)\n", argv[1], argv[2]);
        return 77;
    }
    const juce::File scratch(FM1_SCRATCH_DIR);
    scratch.deleteRecursively();
    scratch.createDirectory();
    setenv("FM1EMU_HOME", scratch.getFullPathName().toRawUTF8(), 1);
    juce::ScopedJuceInitialiser_GUI gui;
    std::printf("rfm1_plugin_test: FM1EMU_HOME=%s\n", scratch.getFullPathName().toRawUTF8());

    // ---- (a) your own file
    std::string feluccaSha;
    juce::MemoryBlock state;
    {
        FM1Processor p;
        Host h(p);
        h.run_ms(300);
        const juce::String err = p.openLocalRfm1(felucca);
        const FM1Processor::Rfm1Firmware rf = p.getRfm1Firmware();
        feluccaSha = s(rf.sha256);
        check(err.isEmpty() && p.isRfm1() && rf.id == "felucca" && rf.local,
              "your own .rfm1: " + s(rf.name) + " " + s(rf.version) + " on the .rfm1 engine" + (err.isEmpty() ? "" : ": " + s(err)));
        check(rfm1cat::userDir().getChildFile(rf.id + "-" + rf.version + ".rfm1").existsAsFile(),
              "  ... kept in " + s(rfm1cat::userDir().getFullPathName()));
        check(p.getCoreInfo().info.id == "rfm1", "  ... the core is the engine (\"rfm1\")");
        h.run_ms(3000);
        check(lcdDrawn(p), "  ... it draws");
        h.run_ms(1000, {62, 66, 69});
        check(h.rms() > 0.003, "  ... a MIDI chord sounds (RMS " + std::to_string(h.rms()) + ")");
        check(p.buttonNames().size() > 10 && p.buttonNames()[10].containsIgnoreCase("PLAY"),
              "  ... the cart's button names: " + s(p.buttonNames()[10]));
        p.getStateInformation(state);
    }
    // ---- (b) the state
    {
        FM1Processor q;
        Host h(q);
        q.setStateInformation(state.getData(), (int)state.getSize());
        h.run_ms(3000);
        const FM1Processor::Rfm1Firmware rf = q.getRfm1Firmware();
        check(q.isRfm1() && s(rf.sha256) == feluccaSha && lcdDrawn(q),
              "the state: a new instance restores " + s(rf.name) + " (by SHA-256, your file) and runs it");
    }
    // ---- (c) a Fantasy CFW cart
    {
        const juce::File folder = scratch.getChildFile("RemoteFM1");
        ecFolder.getChildFile("audio").copyDirectoryTo(folder.getChildFile("audio"));
        FM1Processor::setSharedFolderSetting(folder);
        FM1Processor p;
        Host h(p);
        const juce::String err = p.openLocalRfm1(elasticat);
        h.run_ms(2000);
        check(err.isEmpty() && p.isRfm1() && p.coreIsFantasy() && p.getRfm1Firmware().id == "elasticat",
              "a Fantasy CFW .rfm1 (Elasticat): marked Fantasy" + (err.isEmpty() ? "" : ": " + s(err)));
        Device *d = p.deviceForTest();
        char b[2048] = "";
        if (d && d->core()->ui_info)
            d->core()->ui_info(b, sizeof b);
        const std::string inf = b;
        check(inf.find("scan:done") != std::string::npos && inf.find("files:1") != std::string::npos,
              "  ... it scanned the RemoteFM1 folder: " + inf.substr(0, std::min<size_t>(inf.size(), 120)));
        FM1Processor::setSharedFolderSetting({});
    }
    // ---- (d) the catalog: a fixture release, a download through the Hub's service
    {
        const juce::File rel = scratch.getChildFile("release");
        rel.createDirectory();
        felucca.copyFileTo(rel.getChildFile("felucca-1.8.4.rfm1"));
        rel.getChildFile("SHA256SUMS").replaceWithText(juce::String(feluccaSha) + "  felucca-1.8.4.rfm1\n");
        rel.getChildFile("catalog.json")
            .replaceWithText("{\"schema\":1,\"firmwares\":{\"felucca\":{\"author\":\"Leo Kuroshita\",\"category\":\"Synth\","
                             "\"tag\":\"Multi-engine synth\"}}}");
        setenv("FM1VST_RFM1_RELEASE", juce::URL(rel).toString(false).toRawUTF8(), 1);
        setenv("FM1VST_RFM1_CATALOG", juce::URL(rel.getChildFile("catalog.json")).toString(false).toRawUTF8(), 1);
        rfm1cat::Catalog cat;
        juce::String err;
        const bool ok = rfm1cat::Service::fetchNow(cat, &err);
        const rfm1cat::Entry *e = cat.find("felucca");
        check(ok && e && e->version == "1.8.4" && e->author == "Leo Kuroshita" && e->category == "Synth",
              "the catalog: SHA256SUMS + catalog.json parsed (felucca 1.8.4, its card)" + (ok ? "" : ": " + s(err)));
        if (e) {
            FM1Processor p;
            Host h(p);
            p.selectRfm1Firmware(*e);
            const bool booted = pump([&] { return p.isRfm1(); }, 30);
            h.run_ms(2000);
            const FM1Processor::Rfm1Firmware rf = p.getRfm1Firmware();
            check(booted && !rf.local && hub::packageFile("felucca", "1.8.4", rf.sha256).existsAsFile() && lcdDrawn(p),
                  "  ... picked: downloaded (SHA-256 checked, in the package cache) and running");
        }
    }
    // ---- (e) a bad file
    {
        const juce::File bad = scratch.getChildFile("bad.rfm1");
        bad.replaceWithText("not a module");
        FM1Processor p;
        Host h(p);
        const juce::String before = p.getCoreInfo().info.id;
        const juce::String err = p.openLocalRfm1(bad);
        check(err.isNotEmpty() && p.getCoreInfo().info.id == before,
              "a bad file is refused (" + s(err) + "), " + s(before) + " runs on");
    }
    std::printf("rfm1_plugin_test: %s\n", fails ? "FAIL" : "ok");
    return fails ? 1 : 0;
}
