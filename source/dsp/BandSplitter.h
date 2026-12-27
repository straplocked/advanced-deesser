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

#pragma once

#include <array>
#include <vector>

/**
 * Takes the band above a frequency out of the signal, in linear phase: the
 * band and what is left add up to exactly the delayed input.
 *
 * Moving the frequency crossfades between two kernels, on a fixed grid of
 * samples, so the result does not depend on the host's buffer size.
 */
class BandSplitter
{
public:
    static constexpr int kGrid = 64;

    /** Allocates. */
    void prepare (double sampleRate, float frequency);
    void reset();

    int getLatencySamples() const { return half; }

    /** One stereo frame in, the high band of the frame `latency` samples ago out.
        `frequency` is looked at once per grid step. Without `wanted` only the
        history is kept, which costs next to nothing. */
    void process (const float* in, float* high, int numChannels, float frequency, bool wanted) noexcept;

private:
    void design (std::vector<float>& kernel, float frequency) const noexcept;

    double rate = 48000.0;
    int half = 0, length = 1, position = 0, phase = 0;
    float currentFrequency = 0.0f;
    bool fading = false;
    std::vector<float> window, current, next;
    std::array<std::vector<float>, 2> history;      // every sample twice, so that a full kernel is always in one piece
};
