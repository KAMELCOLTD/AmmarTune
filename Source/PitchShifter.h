#pragma once
#include <vector>
#include <cmath>

// Basic time-domain pitch shifter: two delay-line read heads with Hann crossfade.
struct PitchShifter
{
    std::vector<float> buf;
    int mask = 0, wp = 0;
    float phase = 0.0f, W = 1.0f;

    void prepare (int windowSamples)
    {
        int size = 1;
        while (size < windowSamples * 2 + 8) size <<= 1;
        buf.assign ((size_t) size, 0.0f);
        mask = size - 1;
        wp = 0;
        phase = 0.0f;
        W = (float) windowSamples;
    }

    float process (float in, float ratio)
    {
        buf[(size_t) wp] = in;

        phase += (1.0f - ratio) / W;
        phase -= std::floor (phase);

        float wet = 0.0f;
        for (int h = 0; h < 2; ++h)
        {
            float p = phase + 0.5f * (float) h;
            p -= std::floor (p);
            const float rp = (float) wp - p * W;
            const float fl = std::floor (rp);
            const float fr = rp - fl;
            const int i0 = ((int) fl) & mask;
            const int i1 = (i0 + 1) & mask;
            const float s = buf[(size_t) i0] * (1.0f - fr) + buf[(size_t) i1] * fr;
            const float g = std::sin (3.14159265f * p);
            wet += s * g * g;
        }

        // clean delayed dry signal used when almost no shift is needed
        const float drp = (float) wp - 0.5f * W;
        const float dfl = std::floor (drp);
        const float dfr = drp - dfl;
        const int d0 = ((int) dfl) & mask;
        const int d1 = (d0 + 1) & mask;
        const float dry = buf[(size_t) d0] * (1.0f - dfr) + buf[(size_t) d1] * dfr;

        const float m = std::fmin (1.0f, std::fabs (ratio - 1.0f) / 0.002f);

        wp = (wp + 1) & mask;
        return m * wet + (1.0f - m) * dry;
    }
};
