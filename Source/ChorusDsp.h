#pragma once
// LITTLE CLONE DSP - Small Clone style chorus (JUCE-free so it can be unit tested).
//
// What is based on research (EH Small Clone / Tonepad / ElectroSmash-type analyses):
//   - one 1024-stage MN3007 BBD delay, clocked by a CD4047 whose speed is swept by the LFO
//   - controls: Rate knob + two-position Depth switch, mono, dry + wet summed
//   - BBD bandwidth is limited (anti-alias filter before, reconstruction filter after)
//
// What is NOT confirmed from a real unit, so these are tunable DESIGN CHOICES (see Tuning):
//   base delay, the two depth excursions, the Rate range, the filter corner.
#include <vector>
#include <cmath>
#include <algorithm>

namespace little_clone
{
struct Tuning
{
    static constexpr float baseDelayMs  = 6.0f;   // centre delay of the wet path
    static constexpr float depthLowMs   = 1.0f;   // +/- sweep, Depth switch LOW
    static constexpr float depthHighMs  = 2.5f;   // +/- sweep, Depth switch HIGH
    static constexpr float rateMin      = 0.3f;   // Hz, Rate knob fully CCW
    static constexpr float rateMax      = 6.0f;   // Hz, Rate knob fully CW
    static constexpr float bbdLowpassHz = 5500.0f;// per filter pole (2 poles in, 2 poles out)
    static constexpr float wetGain      = 1.0f;   // unity: level must not drop when effect is on
};

class OnePole
{
public:
    void setCutoff (float fc, float sr) { a = std::exp (-6.28318530718f * fc / sr); }
    void reset() { z = 0.0f; }
    float process (float x) { z = x * (1.0f - a) + z * a; return z; }
private:
    float a = 0.0f, z = 0.0f;
};

class Chorus
{
public:
    void prepare (double sampleRate, int channels)
    {
        sr = (float) sampleRate;
        numCh = std::min (channels, maxCh);
        int size = 1;
        while (size < (int) (sr * 0.05f)) size <<= 1;   // >= 50 ms
        mask = size - 1;
        for (auto& c : ch)
        {
            c.buf.assign ((size_t) size, 0.0f);
            c.w = 0;
            for (auto& p : c.pre)  { p.setCutoff (Tuning::bbdLowpassHz, sr); p.reset(); }
            for (auto& p : c.post) { p.setCutoff (Tuning::bbdLowpassHz, sr); p.reset(); }
        }
        smoothCoef = 1.0f - std::exp (-1.0f / (0.02f * sr)); // ~20 ms
        phase = 0.0f;
        first = true;
    }

    void setParams (float rateHz, bool depthHigh, float mixAmt, float outDb, bool effectOn)
    {
        tRate  = rateHz;
        tDepth = depthHigh ? Tuning::depthHighMs : Tuning::depthLowMs;
        tMix   = mixAmt;
        tOut   = std::pow (10.0f, outDb / 20.0f);
        tOn    = effectOn ? 1.0f : 0.0f;
        if (first) { rate = tRate; depth = tDepth; mix = tMix; out = tOut; on = tOn; first = false; }
    }

    void process (float* const* data, int numSamples, int channels)
    {
        const int n = std::min (channels, numCh);
        for (int i = 0; i < numSamples; ++i)
        {
            rate  += (tRate  - rate)  * smoothCoef;
            depth += (tDepth - depth) * smoothCoef;
            mix   += (tMix   - mix)   * smoothCoef;
            out   += (tOut   - out)   * smoothCoef;
            on    += (tOn    - on)    * smoothCoef;

            phase += rate / sr;
            if (phase >= 1.0f) phase -= 1.0f;
            const float tri = 4.0f * std::fabs (phase - 0.5f) - 1.0f;       // -1..+1 triangle
            const float delaySamp = (Tuning::baseDelayMs + depth * tri) * 0.001f * sr;

            for (int c = 0; c < n; ++c)
            {
                auto& s = ch[c];
                const float dry = data[c][i];

                float x = s.pre[1].process (s.pre[0].process (dry));
                s.buf[(size_t) s.w] = x;
                float wet = hermite (s.buf, s.w, delaySamp);
                wet = s.post[1].process (s.post[0].process (wet)) * Tuning::wetGain;
                s.w = (s.w + 1) & mask;

                const float ang = mix * 1.57079632679f;           // equal-power blend keeps level steady
                const float fx = dry * std::cos (ang) + wet * std::sin (ang);
                data[c][i] = (dry + (fx - dry) * on) * out;
            }
        }
    }

private:
    static constexpr int maxCh = 2;
    struct Chan { std::vector<float> buf; int w = 0; OnePole pre[2], post[2]; };

    float hermite (const std::vector<float>& b, int w, float d) const
    {
        const float pos = (float) w - d;
        const int i0 = (int) std::floor (pos);
        const float f = pos - (float) i0;
        const float y0 = b[(size_t) ((i0 - 1) & mask)];
        const float y1 = b[(size_t) (i0 & mask)];
        const float y2 = b[(size_t) ((i0 + 1) & mask)];
        const float y3 = b[(size_t) ((i0 + 2) & mask)];
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }

    Chan ch[maxCh];
    int numCh = 2, mask = 0;
    float sr = 44100.0f, phase = 0.0f, smoothCoef = 0.01f;
    float rate = 1, depth = 1, mix = 0.5f, out = 1, on = 1;
    float tRate = 1, tDepth = 1, tMix = 0.5f, tOut = 1, tOn = 1;
    bool first = true;
};
} // namespace little_clone
