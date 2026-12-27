/*
 * Advanced De-Esser - Open-source de-esser plugin
 * Copyright (C) 2026 Advanced De-Esser contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include "BandSplitter.h"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr double kPi = 3.14159265358979323846;
    constexpr double kLatencySeconds = 0.00134;     // about 2 kHz from full to nothing, at any sample rate

    float dot (const float* a, const float* b, int n) noexcept
    {
        float sum = 0.0f;
        for (int i = 0; i < n; ++i)
            sum += a[i] * b[i];
        return sum;
    }
}

void BandSplitter::prepare (double sampleRate, float frequency)
{
    rate = sampleRate;
    half = (int) std::lround (kLatencySeconds * rate);
    length = 2 * half + 1;
    window.resize ((size_t) length);
    for (int i = 0; i < length; ++i)
    {
        const double t = 2.0 * kPi * (i + 1) / (length + 1);
        window[(size_t) i] = (float) (0.42 - 0.5 * std::cos (t) + 0.08 * std::cos (2.0 * t));
    }
    current.assign ((size_t) length, 0.0f);
    next.assign ((size_t) length, 0.0f);
    for (auto& h : history)
        h.assign ((size_t) (2 * length), 0.0f);
    currentFrequency = frequency;
    design (current, frequency);
    reset();
}

void BandSplitter::reset()
{
    for (auto& h : history)
        std::fill (h.begin(), h.end(), 0.0f);
    position = phase = 0;
    if (fading)
        std::swap (current, next);
    fading = false;
}

void BandSplitter::design (std::vector<float>& kernel, float frequency) const noexcept
{
    // Windowed low-pass with a gain of exactly 1 at DC, taken from an impulse
    const double w = 2.0 * kPi * std::min ((double) frequency, 0.49 * rate) / rate;
    double sum = 0.0;
    for (int i = 0; i < length; ++i)
    {
        const int n = i - half;
        const double h = (n == 0 ? w / kPi : std::sin (w * n) / (kPi * n)) * (double) window[(size_t) i];
        kernel[(size_t) i] = (float) h;
        sum += h;
    }
    const float scale = (float) (-1.0 / sum);
    for (auto& k : kernel)
        k *= scale;
    kernel[(size_t) half] += 1.0f;
}

void BandSplitter::process (const float* in, float* high, int numChannels, float frequency, bool wanted) noexcept
{
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto& h = history[(size_t) ch];
        h[(size_t) position] = h[(size_t) (position + length)] = in[ch];
    }
    if (++position == length)
        position = 0;

    if (phase == 0)
    {
        if (fading)
        {
            std::swap (current, next);
            fading = false;
        }
        if (std::abs (frequency - currentFrequency) > 1.0e-3f * currentFrequency)
        {
            currentFrequency = frequency;
            design (next, frequency);
            fading = true;
        }
    }

    // The kernel is symmetrical: oldest sample first is as good as newest first
    const float mix = (float) (phase + 1) / (float) kGrid;
    for (int ch = 0; ch < numChannels; ++ch)
    {
        const float* x = history[(size_t) ch].data() + position;
        float y = 0.0f;
        if (wanted)
        {
            y = dot (x, current.data(), length);
            if (fading)
                y += mix * (dot (x, next.data(), length) - y);
        }
        high[ch] = y;
    }
    phase = (phase + 1) % kGrid;
}
