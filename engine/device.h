// SPDX-License-Identifier: GPL-3.0-only
// The device: one loaded core run on the caller's single-thread clock (FM1-VST-PLAN.md 4.1, 4.2).
//
// run_ms() is web/emu_web.c's run_ms (= one millisecond of emu.c's headless loop): tick(ms); a UI frame at ms 0
// and every 15 ms, idle() otherwise; then every 128-frame audio block that has fallen due at 44100 Hz, into a ring
// of int16 stereo frames. render() pulls the device only as far as the host block needs (no lookahead beyond one
// internal block and the resampler's two samples) and resamples to the host rate; at exactly 44100 Hz it is
// bypassed and the floats are the device's int16 samples / 32768.
//
// Threading: all calls on one thread (the audio thread in the plugin), as core-api/fm1core.h requires.
#pragma once
#include <cstdint>
#include <functional>
#include <utility>
#include "fm1core.h"
#include "resampler.h"

class Device {
public:
    explicit Device(const fm1core_t *core);

    const fm1core_t *core() const { return c_; }
    fm1panel_t *panel() const { return c_->panel; }   // the core's panel (fm1core.h ABI 5)

    // power-on: options (flash_path NULL or ram_only: a RAM-only flash, fresh every boot), the default boot guard,
    // panel->ready = 2 (simulated time, before init, exactly as web_boot), init
    void boot(const char *flash_path, bool ram_only);
    // power-on from a flash image in memory (ABI 2 flash_stage): n bytes (short: padded with 0xFF; nullptr / 0: a
    // fresh flash); nothing is written to any file afterwards, the image lives in the core (flash())
    void boot_from(const uint8_t *bytes, uint32_t n);
    bool booted() const { return booted_; }
    bool halted() const { return c_->halted && c_->halted() != 0; }

    // ---- input (web/emu_web.c's exports) ----
    void keys(uint32_t mask);               // bit n: note key n held (0 = F3 .. 26 = G5); a key newly down taps
    void keys_tap(uint32_t mask);           // a press shorter than 1 ms
    // a key's velocity 1..127 for its next press (0: none given, the firmware's default) and its aftertouch 0..100 %:
    // set before the key goes down (panel->key_vel / key_lean)
    void key_vel(int key, int vel);
    void key_lean(int key, int pct);
    void buttons(uint32_t label_mask);      // bit i: label EMU_B_i held (FX SEL .. OCT+), via panel->btn_id
    void buttons_tap(uint32_t label_mask);
    void enc(int role, int32_t detents);    // EMU_E_* role, + clockwise; MASTER: detents x 16 of 1023
    // every detent enc() gave a knob role since power-on (SELECT .. KNOB4; 0 for MASTER): whoever turned it (the
    // plugin tells its own turns from the host's by this)
    int32_t enc_total(int role) const { return role >= 0 && role < EMU_NE - 1 ? enc_total_[role] : 0; }
    void master(int32_t v);                 // the MASTER pot, 0..1023
    int midi_in(uint32_t pkt);              // one USB-MIDI packet in; 0: no room (retry later)
    int midi_out_take(uint32_t *pkt);       // one USB-MIDI packet out; 0: none

    // ---- output ----
    const uint16_t *lcd() const { return c_->panel->lcd; }   // 240 x 240 RGB565, big-endian, as sent
    uint32_t lcd_writes() const { return c_->panel->lcd_writes; }
    // the LED at (column, line): brightness 0..255 (FM1P_LED_*)
    uint8_t led(uint32_t col, uint32_t line) const
    {
        return col < FM1P_NCOL && line < FM1P_NLINE ? c_->panel->led[col][line] : 0;
    }
    int led_level(int id) const;            // key id (0..13 matrix button, 14 + n note key): brightness 0..255
    int led_key_level(int key) const { return led_level(14 + key); }
    int led_button_level(int label) const;  // EMU_B_* label
    // the same as 0 off, 1 dim (any level below lit: faint, dim, mid), 2 lit (fm1p_led_class LIT)
    int led_of(int id) const;
    int led_key(int key) const { return led_of(14 + key); }
    int led_button(int label) const;
    int led_play_green_level() const { return c_->panel->led_play_green; }
    int led_play_green() const;             // PLAY's green LED: 0 or 2 (lit)
    static int led_lv(int level) { return fm1p_led_class((uint8_t)level) == FM1P_LC_LIT ? 2 : level ? 1 : 0; }

    // ---- the flash image (ABI 2) ----
    uint8_t *flash() const { return c_->flash ? c_->flash() : nullptr; }      // flash_size() bytes, the live image
    uint32_t flash_size() const { return c_->flash ? c_->flash_size : 0; }
    uint32_t flash_dirty() const { return c_->flash_dirty ? c_->flash_dirty() : 0; }   // moves on erase / program
    bool flash_sync() { return booted_ && c_->flash_sync ? c_->flash_sync() != 0 : true; }   // see fm1core.h

    // ---- the clock ----
    uint32_t ms() const { return dev_ms_; }
    // one device millisecond. between (optional) runs after the tick and before the frame / idle, with this ms and
    // whether a frame follows: where emu.c's headless loop applies the script (tick, run_script, frame).
    // Without an argument the one set by set_between (if any) runs: so whoever drives the clock (run_ms or
    // render) applies the same input at the same device ms.
    using Between = std::function<void(uint32_t ms, bool frame)>;
    void run_ms(const Between &between = nullptr);
    void set_between(Between b) { between_ = std::move(b); }
    // the UI frame's period, device ms (15: emu.c's; 1: frame() every ms, so a core that draws at the host's pace
    // draws on the firmware's own cadence, as its reference does: the felucca_web golden check)
    void set_frame_period(uint32_t ms) { frame_period_ = ms ? ms : 1u; }
    uint64_t frames_produced() const { return frames_done_; }   // device frames rendered since power-on

    // device frames (44.1 kHz) produced and not yet taken
    uint32_t avail() const { return ring_w_ - ring_r_; }
    // up to max_frames device frames, int16 interleaved stereo, as emu.c's --wav writes them; returns frames taken
    uint32_t take_s16(int16_t *stereo, uint32_t max_frames);
    // drop every frame produced and not taken (a clock run with nobody listening: the plugin's idle clock); a paced
    // render then counts the host's time from the device's own again
    void discard() { ring_r_ = ring_w_, pace_rate_ = 0; }

    // n host frames at host_rate: the device runs as far as needed, then the 44.1 kHz stream is resampled
    // (bypassed at exactly 44100). Changing host_rate restarts the resampler.
    void render(float *L, float *R, uint32_t n, double host_rate);
    // what render buffers ahead, in host frames: one internal block (128 frames at 44.1 kHz) plus the
    // resampler's lookahead (2 input frames) when it is not bypassed
    static uint32_t latency_frames(double host_rate);
    // PACING (set_pace_ms(ms), 0 = off, the default): render() runs the clock by the host's time, not by its demand
    // for frames: before a block, every device ms up to the block's end plus `ms` (the lead). Demand alone runs a
    // whole internal block's worth (~3 device ms) inside whichever host block first needs a frame of it, and nothing in
    // the others: for a native core that is nothing, but an emulated one (fm1emu: 2..4x real time) then spends ~1.5 ms
    // in one 64-frame block of 1.3 ms and is late, though it keeps up on average. Paced, each host block runs its own
    // span of device time (1 ms granularity), evenly. The lead must cover an internal block (2.9 ms) and the
    // resampler's lookahead: 4 ms; it is the added latency (latency()).
    void set_pace_ms(uint32_t ms) { pace_ms_ = ms; }
    uint32_t pace_ms() const { return pace_ms_; }
    uint32_t latency(double host_rate) const;   // this device's: latency_frames, or paced, the lead

    static constexpr uint32_t RING = 8192;  // stereo frames

    // ---- live input (a Fantasy CFW's ain1, docs/VIRTUAL-CARTS.md 8; fm1core.h FM1CORE_AUDIO_IN_SYMBOL) ----
    // The core's two optional calls (both null: no input, the default). While the input is live, the clock calls
    // in(frames) right before each audio() with the same frames, taken from a 44.1 kHz FIFO, and info(state, latency)
    // first whenever either changed; off, it calls info(0, 0) once and no more in().
    void set_audio_in(fm1core_audio_in_fn in, fm1core_audio_in_info_fn info)
    {
        ain_ = in, ain_info_ = info;
    }
    bool audio_in_wanted() const { return ain_ != nullptr; }
    // live or not, and the round trip in 44.1 kHz frames the core is told (VIRTUAL-CARTS.md: output frame j comes back
    // as input frame j + latency). Turning it on starts the FIFO with AIN_PREFILL frames of silence
    void audio_in_state(bool live, uint32_t latency_frames);
    bool audio_in_live() const { return ain_live_; }
    // the host's input for the block about to be rendered (n frames at host_rate; R null: mono, L = R), resampled to
    // 44.1 kHz into the FIFO. Call it before render() for the same block
    void push_input(const float *L, const float *R, uint32_t n, double host_rate);
    uint32_t audio_in_underruns() const { return ain_under_; }
    // the FIFO's head start: one internal block, the resampler's lookahead and a margin, so a block of input is always
    // there when the clock runs one internal block ahead of the host
    static constexpr uint32_t AIN_PREFILL = EMU_BLOCK + 2 * Lagrange4::LOOKAHEAD + 64;

private:
    void pop(float &l, float &r);

    const fm1core_t *c_;
    bool booted_ = false;
    uint32_t dev_ms_ = 0, last_frame_ = 0, frame_period_ = 15;
    uint64_t frames_done_ = 0;
    int32_t enc_total_[EMU_NE - 1] = {};
    int16_t ring_[RING * 2];
    uint32_t ring_w_ = 0, ring_r_ = 0;
    Lagrange4 rs_;
    double rs_rate_ = 0;                    // the host rate rs_ is set up for (0: none)
    uint32_t pace_ms_ = 0;
    uint64_t host_done_ = 0;                // host frames rendered at pace_rate_ (pacing)
    double pace_rate_ = 0;
    void pace(uint32_t n, double host_rate);
    Between between_;
    // live input
    void feed_audio_in();
    fm1core_audio_in_fn ain_ = nullptr;
    fm1core_audio_in_info_fn ain_info_ = nullptr;
    bool ain_live_ = false, ain_sent_live_ = false, ain_ever_ = false;
    uint32_t ain_lat_ = 0, ain_sent_lat_ = 0, ain_under_ = 0;
    int16_t ain_ring_[RING * 2] = {};
    uint32_t ain_w_ = 0, ain_r_ = 0;
    Lagrange4 ain_rs_;
    double ain_rate_ = 0;
    void ain_put(float l, float r);
};
