// SPDX-License-Identifier: GPL-3.0-only
// A Fantasy CFW natively (docs/VIRTUAL-CARTS.md, "Native Fantasy CFWs"): the elasticat core loaded as the plugin
// loads it (CoreLoader: a per-instance copy), probed as a Fantasy CFW (fm1core_fantasy: needs fs1, wants ain1, its
// folders), given the shared folder (fm1core_fs_root: core-glue/elasticat/test_folder, its audio/testloop_bpm120.wav)
// and the live input (Device's ain1 FIFO: the same WAV, latency 256), booted from the glue's saved project
// (test_project.flash: four tracks on the test loop) -- the .rfm1 test's run (core-glue/elasticat/core_elasticat.cmake)
// on the native core: PLAY at 1.5 s, the chord key 25 from 3 s for 4 s; its RMS >= 0.02 and ui_info reads the sample
// from the folder (file:testloop_bpm120.wav ready:1 missing:0), plays (play:1 seq:on) and has the input (ain:1
// lat:256). Then the input turned off (ain:0 lat:0), and a second instance without a folder runs too (its sample
// missing: the cart plays on, as section 6 says). Last, the stem export (PROJECTS B8): nine 24-bit WAVs in the cart's
// /data/exports, the MIX audible.
// argv: MODULE.fm1core TEST_FOLDER PROJECT.flash
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>

#include "test_util.h"

static int fails = 0;
static void check(bool ok, const std::string &what)
{
    std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what.c_str());
    fails += !ok;
}

static std::string ui(const fm1core_t *c)
{
    char b[512] = {};
    if (c->ui_info)
        c->ui_info(b, sizeof b);
    return b;
}

int main(int argc, char **argv)
{
    if (argc < 4) {
        std::printf("usage: fantasy_test MODULE.fm1core TEST_FOLDER PROJECT.flash\n");
        return 2;
    }
    const std::string module = argv[1], source = argv[2], project = argv[3];
    // the cart writes its /data: a scratch copy of the folder (FM1EMU_HOME/RemoteFM1), never the source tree
    namespace fs = std::filesystem;
    const char *home = std::getenv("FM1EMU_HOME");
    const fs::path scratch = fs::u8path(home && *home ? home : ".") / "RemoteFM1";
    std::error_code ec;
    fs::remove_all(scratch, ec);
    fs::create_directories(scratch, ec);
    fs::copy(fs::u8path(source) / "audio", scratch / "audio", fs::copy_options::recursive, ec);
    const std::string folder = scratch.u8string();
    std::string flash, err;
    if (!read_file(project, flash)) {
        std::printf("fantasy_test: cannot read %s: FAIL\n", project.c_str());
        return 1;
    }
    std::vector<int16_t> loop;
    if (!read_wav_s16(folder + "/audio/testloop_bpm120.wav", loop, err) || loop.size() < 2) {
        std::printf("fantasy_test: %s: FAIL\n", err.c_str());
        return 1;
    }
    std::vector<float> inL(loop.size() / 2), inR(loop.size() / 2);
    for (size_t i = 0; i < inL.size(); i++)
        inL[i] = loop[2 * i] / 32768.0f, inR[i] = loop[2 * i + 1] / 32768.0f;

    std::printf("fantasy_test: %s\n", module.c_str());
    CoreInfo info;
    check(CoreLoader::probe(module, info, &err), "probe " + (err.empty() ? std::string("ok") : err));
    check(info.fantasy, "a Fantasy CFW (fm1core_fantasy)");
    check(info.uses("fs1") && info.uses("ain1") && info.fantasy_folders.find("audio:r") != std::string::npos &&
              info.fantasy_folders.find("data:rw") != std::string::npos,
          "needs " + info.fantasy_needs + ", wants " + info.fantasy_wants + ", folders " + info.fantasy_folders);

    for (int pass = 0; pass < 2; pass++) {
        const bool withFolder = pass == 0;
        std::printf("  -- %s\n", withFolder ? "with the folder and the input" : "without a folder (a second instance)");
        std::unique_ptr<LoadedCore> lc = CoreLoader::load(module, &err);
        if (!lc) {
            check(false, "load: " + err);
            break;
        }
        auto root = reinterpret_cast<fm1core_fs_root_fn>(lc->symbol(FM1CORE_FS_ROOT_SYMBOL));
        auto ain = reinterpret_cast<fm1core_audio_in_fn>(lc->symbol(FM1CORE_AUDIO_IN_SYMBOL));
        auto ainfo = reinterpret_cast<fm1core_audio_in_info_fn>(lc->symbol(FM1CORE_AUDIO_IN_INFO_SYMBOL));
        check(root && ain && ainfo, "fm1core_fs_root, fm1core_audio_in, fm1core_audio_in_info exported");
        if (!root || !ain || !ainfo)
            break;
        if (withFolder)
            root(folder.c_str());
        Device dev(lc->core());
        if (withFolder) {
            dev.set_audio_in(ain, ainfo);
            dev.audio_in_state(true, 256);
        }
        dev.boot_from(reinterpret_cast<const uint8_t *>(flash.data()), (uint32_t)flash.size());
        size_t at = 0;                           // (the input loops, 10 ms ahead of the clock)
        double sum = 0;
        uint64_t n = 0;
        // The core scans the folder and loads the sample on its own thread, while the emulator here runs far faster
        // than real time: before PLAY, hold the clock at 1.4 s (up to 20 s of real time) until the sample is ready,
        // or a busy runner fails the test (scan:busy slot1:loading)
        const auto waitUntil = std::chrono::steady_clock::now() + std::chrono::seconds(20);
        for (uint32_t ms = 0; ms < 7000; ms += 10) {
            const bool hold = withFolder && ms == 1400 && ui(lc->core()).find("ready:1") == std::string::npos &&
                              std::chrono::steady_clock::now() < waitUntil;
            if (hold)
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            if (withFolder) {
                float l[441], r[441];
                for (int k = 0; k < 441; k++, at = (at + 1) % inL.size())
                    l[k] = inL[at], r[k] = inR[at];
                dev.push_input(l, r, 441, 44100.0);
            }
            if (ms == 1500)
                dev.buttons(1u << EMU_B_PLAY);
            if (ms == 1560)
                dev.buttons(0);
            if (ms == 3000)
                dev.keys(1u << 25);
            for (int k = 0; k < 10; k++)
                dev.run_ms();
            int16_t s[2 * 1024];
            uint32_t got;
            while ((got = dev.take_s16(s, 1024)) > 0)
                if (ms >= 3000)
                    for (uint32_t i = 0; i < 2 * got; i++, n++)
                        sum += (double)s[i] * s[i];
            if (hold)
                ms -= 10;                        // (this 10 ms again: the input and the core keep running)
        }
        const double rms = n ? std::sqrt(sum / (double)n) / 32768.0 : 0;
        const std::string u = ui(lc->core());
        std::printf("        ui_info: %s\n        rms %.4f, input underruns %u\n", u.c_str(), rms, dev.audio_in_underruns());
        if (withFolder) {
            check(rms >= 0.02, "the chord sounds (RMS >= 0.02)");
            for (const char *want : {"ec0.6.", "play:1", "file:testloop_bpm120.wav", "ready:1", "missing:0", "seq:on",
                                     "ain:1", "lat:256"})
                check(u.find(want) != std::string::npos, std::string("ui_info has ") + want);
            check(dev.audio_in_underruns() == 0, "the input FIFO never ran dry");
            dev.audio_in_state(false, 0);       // the input off: info(0, 0) before the next block
            for (int k = 0; k < 100; k++)
                dev.run_ms();
            const std::string u2 = ui(lc->core());
            check(u2.find("ain:0") != std::string::npos && u2.find("lat:0") != std::string::npos,
                  "input off: ui_info has ain:0 lat:0");
            check(fs::is_directory(scratch / "data" / "elasticat"), "its own files went to <folder>/data/elasticat");
        } else {
            check(u.find("ready:1 missing:0") == std::string::npos, "no folder: the sample is not ready (" + u + ")");
            check(u.find("ain:1") == std::string::npos, "no input given: not ain:1");
        }
    }
    // the stem export (Elasticat 0.6.98): stopped, SAVE (FILE) tapped twice opens PROJECTS, B8 (key 17) plays the pattern once and
    // writes T1..T6, S1, S2 and MIX as 24-bit WAVs into its /data/exports/ (<folder>/data/elasticat/exports/)<PROJECT>-<PATTERN>-<nnn>/ through the host's
    // file layer (FS_MKDIR, FS_WRITE at offsets)
    std::printf("  -- the stem export\n");
    if (std::unique_ptr<LoadedCore> lc = CoreLoader::load(module, &err)) {
        auto root = reinterpret_cast<fm1core_fs_root_fn>(lc->symbol(FM1CORE_FS_ROOT_SYMBOL));
        if (root)
            root(folder.c_str());
        Device dev(lc->core());
        dev.boot_from(reinterpret_cast<const uint8_t *>(flash.data()), (uint32_t)flash.size());
        auto step = [&](uint32_t ms) {
            for (uint32_t t = 0; t < ms; t += 10) {
                for (int k = 0; k < 10; k++)
                    dev.run_ms();
                int16_t d[2 * 1024];
                while (dev.take_s16(d, 1024) > 0) {
                }
            }
        };
        const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(20);
        while (ui(lc->core()).find("ready:1") == std::string::npos && std::chrono::steady_clock::now() < until) {
            step(10);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        step(500);
        for (int tap = 0; tap < 2; tap++) {     // (FILE tapped twice: PROJECTS)
            dev.buttons(1u << EMU_B_SAVE);
            step(60);
            dev.buttons(0);
            step(150);
        }
        step(300);
        std::printf("        ui_info: %s\n", ui(lc->core()).c_str());
        dev.keys(1u << 17);              // (B8: B9 is key 20, B10 22, B11 25)
        step(60);
        dev.keys(0);
        // the export: the pattern once plus its tails, the render holding while the writes catch up
        const fs::path exports = scratch / "data" / "elasticat" / "exports";
        fs::path dir;
        bool done = false;
        const auto until2 = std::chrono::steady_clock::now() + std::chrono::seconds(60);
        for (uint32_t ms = 0; !done && ms < 60000 && std::chrono::steady_clock::now() < until2; ms += 100) {
            step(100);
            if (dir.empty() && fs::is_directory(exports, ec))
                for (const auto &e : fs::directory_iterator(exports, ec))
                    dir = e.path();
            if (!dir.empty() && ms % 1000 == 0) {
                // done once MIX.wav's header holds its final size (the header is rewritten last)
                std::string mix;
                done = read_file((dir / "MIX.wav").u8string(), mix) && mix.size() > 44 &&
                       (uint32_t)((uint8_t)mix[40] | (uint8_t)mix[41] << 8 | (uint8_t)mix[42] << 16 |
                                  (uint32_t)(uint8_t)mix[43] << 24) == mix.size() - 44;
            }
            if (!done)
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        std::printf("        ui_info: %s\n        exported to %s\n", ui(lc->core()).c_str(), dir.u8string().c_str());
        check(!dir.empty(), "the export made its folder in <folder>/data/elasticat/exports");
        int whole = 0;
        for (const char *n : {"T1", "T2", "T3", "T4", "T5", "T6", "S1", "S2", "MIX"}) {
            std::string w;
            if (!dir.empty() && read_file((dir / (std::string(n) + ".wav")).u8string(), w) && w.size() > 44 + 44100 &&
                w.compare(0, 4, "RIFF") == 0 && w.compare(8, 4, "WAVE") == 0 && (uint8_t)w[34] == 24)
                whole++;
        }
        std::string mix;
        double msum = 0;
        size_t mn = 0;
        if (!dir.empty() && read_file((dir / "MIX.wav").u8string(), mix))
            for (size_t i = 44; i + 3 <= mix.size(); i += 3, mn++) {
                const int32_t v = (int32_t)((uint32_t)(uint8_t)mix[i] << 8 | (uint32_t)(uint8_t)mix[i + 1] << 16 |
                                            (uint32_t)(uint8_t)mix[i + 2] << 24) >> 8;
                msum += (double)v * v;
            }
        const double mrms = mn ? std::sqrt(msum / (double)mn) / 8388608.0 : 0;
        check(mrms >= 0.02, "the MIX sounds (RMS " + std::to_string(mrms) + " >= 0.02)");
        check(done && whole == 9, "T1..T6, S1, S2, MIX: nine 24-bit WAVs, each over a second (" +
                                      std::to_string(whole) + " of 9)");
    } else {
        check(false, "load: " + err);
    }
    std::printf("fantasy_test: %s\n", fails ? "FAIL" : "ok");
    return fails ? 1 : 0;
}
