// SPDX-License-Identifier: GPL-3.0-only
// VideoRecorder.h elsewhere than macOS (VideoRecorder.mm is AVFoundation): every call fails, saying so. The video
// sheet then reports that recording is not available on this platform.
#include "VideoRecorder.h"

#include <juce_events/juce_events.h>

namespace fm1video {

static const char *kWhy = "video recording needs macOS (AVFoundation) in this version";

struct Encoder::Impl {};

int defaultBitrate(int w, int h, int fps)
{
    const double px = (double)w * h * fps;
    return (int)(8000000.0 * px / (1920.0 * 1080.0 * 30.0));
}

Encoder::Encoder() = default;
Encoder::~Encoder() = default;
bool Encoder::open(const EncoderSpec &, juce::String &error)
{
    error = kWhy;
    return false;
}
bool Encoder::isOpen() const { return false; }
bool Encoder::addVideo(int64_t, const uint8_t *, int, int) { return false; }
bool Encoder::addAudio(int, int64_t, const float *, int, int) { return false; }
bool Encoder::audioReady(int) const { return false; }
bool Encoder::finish(int64_t, juce::String &error)
{
    error = kWhy;
    return false;
}
bool Encoder::failed() const { return true; }
juce::String Encoder::error() const { return kWhy; }

MicAccess micAccess() { return MicAccess::unsupported; }
void requestMicAccess(std::function<void(bool)> done)
{
    if (done)
        juce::MessageManager::callAsync([done] { done(false); });
}

Probe probe(const juce::File &)
{
    Probe p;
    p.error = kWhy;
    return p;
}
bool decodeVideo(const juce::File &, const std::function<bool(double, const uint8_t *, int, int, int)> &,
                 juce::String &error)
{
    error = kWhy;
    return false;
}
bool decodeAudio(const juce::File &, int, std::vector<float> &, int &, double &, juce::String &error)
{
    error = kWhy;
    return false;
}

}   // namespace fm1video
