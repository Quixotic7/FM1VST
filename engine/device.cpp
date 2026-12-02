// SPDX-License-Identifier: GPL-3.0-only
// The device clock (web/emu_web.c run_ms), its input and output, and the host-rate render.
#include "device.h"

#include <cmath>
#include <cstring>

Device::Device(const fm1core_t *core) : c_(core) { std::memset(ring_, 0, sizeof ring_); }

void Device::boot(const char *flash_path, bool ram_only)
{
    if (booted_)
        return;
    const bool ram = ram_only || !flash_path;
    c_->options(ram ? nullptr : flash_path, ram ? 1 : 0, 0, 1);   // (headless = 1: never the default file)
    if (c_->boot_options)
        c_->boot_options(-1, nullptr, -1);  // a power-on with a clean guard record (emu.c's defaults)
    c_->panel->ready = 2;                   // simulated time (fm1_ticks = the device clock), before init
    c_->init(0);
    booted_ = true;
}

void Device::boot_from(const uint8_t *bytes, uint32_t n)
{
    if (booted_)
        return;
    c_->flash_stage(bytes, bytes ? n : 0u);
    c_->options(FM1CORE_FLASH_STAGED, 0, 0, 1);
    if (c_->boot_options)
        c_->boot_options(-1, nullptr, -1);
    c_->panel->ready = 2;
    c_->init(0);
    booted_ = true;
}

// ------------------------------------------------------------------ input ---
void Device::keys(uint32_t m)
{
    fm1panel_t *h = c_->panel;
    m &= (1u << FM1P_NKEY) - 1u;
    h->keys_tap |= m & ~h->keys;
    h->keys = m;
}
void Device::keys_tap(uint32_t m) { c_->panel->keys_tap |= m & ((1u << FM1P_NKEY) - 1u); }
void Device::key_vel(int key, int vel)
{
    if (key >= 0 && key < FM1P_NKEY)
        c_->panel->key_vel[key] = (uint8_t)(vel < 0 ? 0 : vel > 127 ? 127 : vel);
}
void Device::key_lean(int key, int pct)
{
    if (key >= 0 && key < FM1P_NKEY)
        c_->panel->key_lean[key] = (uint8_t)(pct < 0 ? 0 : pct > 100 ? 100 : pct);
}

static uint32_t btn_matrix(const fm1panel_t *h, uint32_t m)   // label bits (EMU_B_*) -> matrix bits
{
    uint32_t b = 0;
    for (uint32_t i = 0; i < EMU_NB; i++)
        if (m & (1u << i))
            b |= 1u << h->btn_id[i];
    return b;
}
void Device::buttons(uint32_t m)
{
    fm1panel_t *h = c_->panel;
    const uint32_t b = btn_matrix(h, m);
    h->buttons_tap |= b & ~h->buttons;
    h->buttons = b;
}
void Device::buttons_tap(uint32_t m) { c_->panel->buttons_tap |= btn_matrix(c_->panel, m); }

void Device::enc(int role, int32_t n)
{
    fm1panel_t *h = c_->panel;
    if (role == EMU_E_MASTER) {
        const int32_t m = h->master + n * 16;
        h->master = m < 0 ? 0 : m > 1023 ? 1023 : m;
    } else if (role >= 0 && role < EMU_NE - 1) {
        h->enc[h->enc_id[role]] += n * h->enc_dir[role];
        enc_total_[role] += n;
    }
}
void Device::master(int32_t v) { c_->panel->master = v < 0 ? 0 : v > 1023 ? 1023 : v; }
int Device::midi_in(uint32_t pkt) { return booted_ ? c_->midi_in(pkt) : 0; }
int Device::midi_out_take(uint32_t *pkt) { return booted_ ? c_->midi_out_take(pkt) : 0; }

// ----------------------------------------------------------------- output ---
int Device::led_level(int id) const           // emu_web.c led_of, as a level
{
    const fm1panel_t *h = c_->panel;
    for (int r = 1; r <= FM1P_NLINE; r++)
        for (int col = 0; col < FM1P_NCOL; col++)
            if (c_->keymap[r * FM1P_NCOL + col] == id)
                return h->led[col][r - 1];
    return 0;
}
int Device::led_button_level(int label) const
{
    return label >= 0 && label < EMU_NB ? led_level(c_->panel->btn_id[label]) : 0;
}
int Device::led_of(int id) const { return led_lv(led_level(id)); }
int Device::led_button(int label) const { return led_lv(led_button_level(label)); }
int Device::led_play_green() const { return led_lv(c_->panel->led_play_green) == 2 ? 2 : 0; }

// ------------------------------------------------------------------ clock ---
void Device::run_ms(const Between &between)   // emu_web.c run_ms (emu.c bench: tick, script, frame, audio)
{
    const uint32_t ms = dev_ms_++;
    c_->tick(ms);
    const bool frame = ms == 0 || ms - last_frame_ >= frame_period_;
    if (between)
        between(ms, frame);
    else if (between_)
        between_(ms, frame);
    if (frame) {
        last_frame_ = ms;
        c_->frame();
    } else {
        c_->idle();
    }
    while (frames_done_ + EMU_BLOCK <= (uint64_t)ms * EMU_FS / 1000u) {
        int16_t blk[EMU_BLOCK * 2];
        if (ain_)
            feed_audio_in();                    // (ain1: the input for this very block, right before audio())
        c_->audio(blk, EMU_BLOCK);
        if (ring_w_ - ring_r_ > RING - EMU_BLOCK)
            ring_r_ = ring_w_ - (RING - EMU_BLOCK);   // (overrun: nobody takes the audio; the oldest goes)
        for (uint32_t k = 0; k < EMU_BLOCK; k++) {
            const uint32_t i = ring_w_++ % RING;
            ring_[2 * i] = blk[2 * k];
            ring_[2 * i + 1] = blk[2 * k + 1];
        }
        frames_done_ += EMU_BLOCK;
    }
}

uint32_t Device::take_s16(int16_t *out, uint32_t max_frames)
{
    uint32_t n = 0;
    while (n < max_frames && ring_r_ != ring_w_) {
        const uint32_t i = ring_r_++ % RING;
        out[2 * n] = ring_[2 * i];
        out[2 * n + 1] = ring_[2 * i + 1];
        n++;
    }
    return n;
}

void Device::pop(float &l, float &r)          // one device frame, the clock run until it exists
{
    while (ring_r_ == ring_w_)
        run_ms();
    const uint32_t i = ring_r_++ % RING;
    l = (float)ring_[2 * i] * (1.0f / 32768.0f);
    r = (float)ring_[2 * i + 1] * (1.0f / 32768.0f);
}

// pacing: the clock up to the end of this host block plus the lead, before any frame is taken (see device.h)
void Device::pace(uint32_t n, double host_rate)
{
    if (pace_rate_ != host_rate) {          // (a new rate: counted from the device's own time)
        pace_rate_ = host_rate;
        host_done_ = (uint64_t)((double)dev_ms_ * host_rate / 1000.0);
    }
    host_done_ += n;
    const uint32_t want = (uint32_t)std::ceil((double)host_done_ * 1000.0 / host_rate) + pace_ms_;
    while (dev_ms_ < want)
        run_ms();
}

uint32_t Device::latency(double host_rate) const
{
    if (!pace_ms_)
        return latency_frames(host_rate);
    return (uint32_t)std::ceil((pace_ms_ * (double)EMU_FS / 1000.0 + (host_rate == (double)EMU_FS ? 0 : Lagrange4::LOOKAHEAD)) *
                               host_rate / (double)EMU_FS);
}

void Device::render(float *L, float *R, uint32_t n, double host_rate)
{
    if (!booted_) {
        std::memset(L, 0, n * sizeof *L);
        std::memset(R, 0, n * sizeof *R);
        return;
    }
    if (pace_ms_)
        pace(n, host_rate);
    if (host_rate == (double)EMU_FS) {        // bypass: the device's samples as they are
        rs_rate_ = 0;
        for (uint32_t k = 0; k < n; k++)
            pop(L[k], R[k]);
        return;
    }
    if (rs_rate_ != host_rate) {
        rs_.reset((double)EMU_FS, host_rate);
        rs_rate_ = host_rate;
    }
    for (uint32_t k = 0; k < n; k++) {
        while (rs_.need()) {
            float l, r;
            pop(l, r);
            rs_.push(l, r);
        }
        rs_.take(L[k], R[k]);
    }
}

uint32_t Device::latency_frames(double host_rate)
{
    if (host_rate == (double)EMU_FS)
        return EMU_BLOCK;
    return (uint32_t)std::ceil((double)(EMU_BLOCK + Lagrange4::LOOKAHEAD) * host_rate / (double)EMU_FS);
}

// ------------------------------------------------------------ live input ---
void Device::audio_in_state(bool live, uint32_t latency_frames)
{
    if (live && !ain_live_) {                   // (on: the FIFO starts again, AIN_PREFILL frames of silence ahead)
        ain_w_ = ain_r_ = 0;
        std::memset(ain_ring_, 0, sizeof ain_ring_);
        ain_w_ = AIN_PREFILL;
        ain_rate_ = 0;
    }
    ain_live_ = live;
    ain_lat_ = live ? latency_frames : 0u;
}

void Device::ain_put(float l, float r)
{
    auto s16 = [](float v) {
        const float x = v * 32768.0f;
        return (int16_t)(x >= 32767.0f ? 32767 : x <= -32768.0f ? -32768 : (int)std::lrint(x));
    };
    if (ain_w_ - ain_r_ >= RING)                // (nobody takes it: the oldest goes)
        ain_r_ = ain_w_ - (RING - 1);
    const uint32_t i = ain_w_++ % RING;
    ain_ring_[2 * i] = s16(l);
    ain_ring_[2 * i + 1] = s16(r);
}

void Device::push_input(const float *L, const float *R, uint32_t n, double host_rate)
{
    if (!ain_ || !ain_live_ || !L)
        return;
    if (!R)
        R = L;
    if (host_rate == (double)EMU_FS) {          // (bypass: the host's frames as they are)
        ain_rate_ = 0;
        for (uint32_t k = 0; k < n; k++)
            ain_put(L[k], R[k]);
    } else {
        if (ain_rate_ != host_rate) {
            ain_rs_.reset(host_rate, (double)EMU_FS);
            ain_rate_ = host_rate;
        }
        for (uint32_t k = 0; k < n; k++) {
            ain_rs_.push(L[k], R[k]);
            while (ain_rs_.need() == 0) {
                float l, r;
                ain_rs_.take(l, r);
                ain_put(l, r);
            }
        }
    }
    // (the clock and the host drift apart over hours: more than a block beyond the head start is dropped, so the
    // round trip stays what the core was told)
    const uint32_t keep = AIN_PREFILL + 2 * EMU_BLOCK;
    if (ain_w_ - ain_r_ > keep + 4 * EMU_BLOCK)
        ain_r_ = ain_w_ - keep;
}

void Device::feed_audio_in()
{
    if (ain_info_ && (ain_live_ != ain_sent_live_ || ain_lat_ != ain_sent_lat_ || !ain_ever_)) {
        if (ain_live_ || ain_ever_)             // (never told "off" before it was ever on)
            ain_info_(ain_live_ ? 1u : 0u, ain_lat_);
        ain_sent_live_ = ain_live_;
        ain_sent_lat_ = ain_lat_;
        ain_ever_ = ain_ever_ || ain_live_;
    }
    if (!ain_live_)
        return;
    int16_t in[EMU_BLOCK * 2];
    uint32_t k = 0;
    for (; k < EMU_BLOCK && ain_r_ != ain_w_; k++) {
        const uint32_t i = ain_r_++ % RING;
        in[2 * k] = ain_ring_[2 * i];
        in[2 * k + 1] = ain_ring_[2 * i + 1];
    }
    if (k < EMU_BLOCK) {
        ain_under_++;
        std::memset(in + 2 * k, 0, (EMU_BLOCK - k) * 4u);
    }
    ain_(in, EMU_BLOCK);
}
