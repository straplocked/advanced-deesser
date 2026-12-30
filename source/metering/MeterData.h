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
#include "../utils/Constants.h"
#include "ScrollingLevelHistory.h"
#include <array>
#include <atomic>
#include <vector>

/** What the meters show. Levels in dB; they fall slowly, so that no peak between two frames gets lost. */
struct MeterFrame
{
    using Pair = std::array<float, 2>;
    int numChannels = 2;
    Pair input  { Constants::kMeterMinDB, Constants::kMeterMinDB };
    Pair output { Constants::kMeterMinDB, Constants::kMeterMinDB };
    Pair outputPeak { -100.0f, -100.0f };       // highest since the last reset
    float reduction = 0.0f;                     // positive dB
    float highestReduction = 0.0f;              // since the last reset
    float keyLevel = -100.0f;                   // what the threshold is compared with
};

/**
 * Takes the levels from the audio thread to the window, without locks: the
 * newest frame, the display history (100 points a second) and the key signal
 * for the spectrum. When no window reads, new history is dropped.
 */
class MeterData
{
public:
    void prepare (double sampleRate, int numChannels);
    void reset();

    // Audio thread, once per sample
    void pushKey (float key, float levelDb) noexcept
    {
        keyLevel = std::max (keyLevel, levelDb);
        keyChunk[(size_t) keyFill] = key;
        if (++keyFill == (int) keyChunk.size())
            sendKey();
    }
    void pushOutput (const std::array<float, 2>& input, const std::array<float, 2>& output, float reductionDb) noexcept
    {
        for (size_t ch = 0; ch < 2; ++ch)
        {
            inputPeak[ch] = std::max (inputPeak[ch], std::abs (input[ch]));
            outputPeak[ch] = std::max (outputPeak[ch], std::abs (output[ch]));
        }
        reduction = std::max (reduction, reductionDb);
        if (++pointFill >= pointLength)
            finishPoint();
    }
    /** Audio thread, after every block. */
    void publish() noexcept;

    // Window
    /** Thread-safe: the highest peaks start again. */
    void resetPeaks() { peakResetRequested.store (true); }
    bool readFrame (MeterFrame& result)
    {
        if (! frames.swapRead())
            return false;
        result = *frames.getReadPointer();
        return true;
    }
    template <typename Consumer>
    void readHistory (Consumer&& consume)
    {
        const auto scope = historyFifo.read (historyFifo.getNumReady());
        scope.forEach ([&] (int index) { consume (historyPoints[(size_t) index]); });
    }
    /** The key signal in front of the band filter. */
    template <typename Consumer>
    void readKey (Consumer&& consume)
    {
        const auto scope = keyFifo.read (keyFifo.getNumReady());
        scope.forEach ([&] (int index) { consume (keySamples[(size_t) index]); });
    }
    double getSampleRate() const { return rate.load(); }
    /** In dB (<= 0), falling as slowly as the meter does. Any thread. */
    float getReduction() const { return shownReduction.load (std::memory_order_relaxed); }

private:
    void finishPoint() noexcept;
    void sendKey() noexcept;

    std::atomic<double> rate { 48000.0 };
    std::atomic<float> shownReduction { 0.0f };
    int pointLength = 480, pointFill = 0;
    std::array<float, 2> inputPeak {}, outputPeak {};
    float reduction = 0.0f, keyLevel = -100.0f;
    float levelFall = 0.26f, reductionFall = 0.4f;      // per point

    MeterFrame current;
    bool changed = false;
    pfs::TripleBuffer<MeterFrame> frames;
    std::atomic<bool> peakResetRequested { false };

    juce::AbstractFifo historyFifo { 2048 };
    std::vector<ScrollingHistoryPoint> historyPoints = std::vector<ScrollingHistoryPoint> (2048);

    std::array<float, 64> keyChunk {};
    int keyFill = 0;
    juce::AbstractFifo keyFifo { 1 << 15 };
    std::vector<float> keySamples = std::vector<float> (1 << 15);
};
