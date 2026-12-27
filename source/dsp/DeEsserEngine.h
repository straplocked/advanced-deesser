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

#include <juce_audio_basics/juce_audio_basics.h>
#include <pfs_core/pfs_core.h>
#include "BandSplitter.h"
#include "SibilanceDetector.h"
#include "../metering/MeterData.h"
#include "../parameters/DeEsserParameters.h"
#include <array>
#include <cstdint>
#include <vector>

/**
 * Signal flow, mono or stereo, nothing allocated after prepare():
 *
 *   input gain/pan -+-> key (or external sidechain) -> SibilanceDetector -> depth 0..1
 *                   |
 *                   +-> delay --------------------------------------------(+)-> output gain/pan -> bypass
 *                   |                                                      |
 *                   +-> [band above the low frequency] -> oversample up -> x (gain - 1) -> down
 *
 * What is taken away is made separately and added to the delayed input. While
 * nothing triggers, the output is the input, bit for bit, and neither
 * oversampling nor the band split leaves a trace.
 *
 * With lookahead on, the latency is always the same (lookahead maximum + band
 * split + longest oversampling filter), so every control can move while the
 * music plays. With lookahead off there is no latency at all; Split Band is
 * then a dynamic shelf instead of a linear-phase split.
 */
class DeEsserEngine
{
public:
    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();
    void setParameters (const DeEsserParameters& newParameters) { parameters = newParameters; }

    /** sidechain: used when the External Sidechain control is on; may be null. */
    void process (juce::AudioBuffer<float>& buffer, const juce::AudioBuffer<float>* sidechain);

    /** For the latency reported to the host. */
    int getLatencySamples() const { return lookaheadActive ? fullLatency : 0; }

    MeterData& getMeterData() { return meters; }

private:
    using Frame = std::array<float, 2>;

    /** One value on its way to another: a fixed time constant per sample. */
    struct Smoothed
    {
        float value = 0.0f, coefficient = 0.01f;
        void prepare (double ms, double rate) { coefficient = (float) (1.0 - std::exp (-1000.0 / (ms * rate))); }
        float next (float target) noexcept
        {
            value += coefficient * (target - value);
            if (std::abs (target - value) < 1.0e-5f)
                value = target;
            return value;
        }
    };

    /** A delay line with a fixed maximum. */
    struct Ring
    {
        std::vector<float> data;
        int mask = 0;
        void prepare (int maxDelay);
        void clear() { std::fill (data.begin(), data.end(), 0.0f); }
        void write (int64_t at, float x) noexcept { data[(size_t) (at & mask)] = x; }
        float read (int64_t at) const noexcept    { return data[(size_t) (at & mask)]; }
        float read (double at) const noexcept
        {
            const auto whole = (int64_t) std::floor (at);
            const float a = read (whole), b = read (whole + 1);
            return a + (float) (at - (double) whole) * (b - a);
        }
    };

    /** Holds the depth for a moment, then lets go: noise must not make the gain flutter. */
    struct Ballistics
    {
        float held = 0.0f, value = 0.0f;
        int holdLeft = 0;
        float process (float depth, int holdSamples, float attack, float release) noexcept;
        void reset() { *this = {}; }
    };

    /** What the gains do to one frame: out = same * in + cross * (other channel). */
    struct Matrix
    {
        Frame same {};
        float cross = 0.0f;
    };

    void processChunk (float* const* data, const float* const* sidechain, int numSidechainChannels, int numSamples);
    Matrix makeMatrix (const Frame& depth, float range, float middleSide) const noexcept;
    Frame shelfCorrection (const Frame& in, const Frame& depth, float range, float middleSide, float frequency) noexcept;
    void applyModeChange();
    void updateDelays();

    DeEsserParameters parameters;
    MeterData meters;
    double rate = 48000.0;
    int maxBlock = 512, channels = 2;
    bool prepared = false;

    std::array<SibilanceDetector, 2> detectors;
    std::array<Ballistics, 2> ballistics;
    BandSplitter splitter;
    pfs::Oversampler<2> oversampler;
    juce::AudioBuffer<float> work;                  // what is taken away
    std::vector<Matrix> matrices;                   // one per base-rate sample
    Matrix lastMatrix;
    std::vector<Frame> depthOut, dryOut, listenOut; // aligned with the output

    int64_t now = 0;
    std::array<Ring, 2> rawInput, input, keyBand, depthLine;

    // Delays in samples
    int fullLatency = 0, maxLookahead = 0;
    int targetDelay = 0;                            // lets shorter oversampling filters catch up
    float gainDelay = 0.0f;                         // from detecting to the multiplication, without lookahead

    // Zero-latency split: two first-order shelves in a row
    std::array<Frame, 2> shelfState {};
    bool shelfInMiddleSide = false;

    Smoothed threshold, range, lowFrequency, highFrequency, lookahead, link, side, split;
    std::array<Smoothed, 2> inGain, outGain;
    Smoothed external, bypass, delta, listenKey, listenTrigger;

    // Turning lookahead on or off moves the audio in time, and another
    // oversampling factor empties its filters: both happen in a short fade.
    // Oversampling only fades what is taken away.
    enum class Fade { none, out, in };
    struct Fader
    {
        Fade state = Fade::none;
        float gain = 1.0f;
        int hold = 0;
        float next (float step) noexcept;
    };
    Fader outputFade, correctionFade;
    float fadeStep = 0.004f;
    bool lookaheadActive = true;
};
