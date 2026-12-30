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

#include "MeterData.h"
#include <algorithm>
#include <cmath>

namespace
{
    float toDb (float gain) { return gain < 1.0e-5f ? -100.0f : 20.0f * std::log10 (gain); }
}

void MeterData::prepare (double sampleRate, int numChannels)
{
    rate.store (sampleRate);
    pointLength = std::max (1, (int) std::lround (sampleRate / ScrollingLevelHistory::kPointsPerSecond));
    frames.resize (1);
    current.numChannels = numChannels;
    reset();
}

void MeterData::reset()
{
    const int channels = current.numChannels;
    current = {};
    current.numChannels = channels;
    pointFill = keyFill = 0;
    inputPeak = outputPeak = {};
    reduction = 0.0f;
    keyLevel = -100.0f;
    changed = true;
}

void MeterData::finishPoint() noexcept
{
    if (peakResetRequested.exchange (false))
    {
        current.outputPeak = { -100.0f, -100.0f };
        current.highestReduction = 0.0f;
    }

    ScrollingHistoryPoint point;
    for (size_t ch = 0; ch < 2; ++ch)
    {
        const float in = toDb (inputPeak[ch]), out = toDb (outputPeak[ch]);
        current.input[ch] = std::max ({ in, current.input[ch] - levelFall, Constants::kMeterMinDB });
        current.output[ch] = std::max ({ out, current.output[ch] - levelFall, Constants::kMeterMinDB });
        current.outputPeak[ch] = std::max (out, current.outputPeak[ch]);
        point.inputLevel = std::max (point.inputLevel, in);
        point.outputLevel = std::max (point.outputLevel, out);
    }
    point.gainReduction = -reduction;
    current.reduction = std::max (reduction, current.reduction - reductionFall);
    current.highestReduction = std::max (current.highestReduction, reduction);
    current.keyLevel = std::max (keyLevel, current.keyLevel - 2.0f * levelFall);
    changed = true;

    const auto scope = historyFifo.write (1);
    if (scope.blockSize1 > 0)
        historyPoints[(size_t) scope.startIndex1] = point;
    else if (scope.blockSize2 > 0)
        historyPoints[(size_t) scope.startIndex2] = point;

    pointFill = 0;
    inputPeak = outputPeak = {};
    reduction = 0.0f;
    keyLevel = -100.0f;
}

void MeterData::sendKey() noexcept
{
    keyFill = 0;
    if (keyFifo.getFreeSpace() < (int) keyChunk.size())
        return;
    int at = 0;
    const auto scope = keyFifo.write ((int) keyChunk.size());
    scope.forEach ([&] (int index) { keySamples[(size_t) index] = keyChunk[(size_t) at++]; });
}

void MeterData::publish() noexcept
{
    if (! changed)
        return;
    changed = false;
    shownReduction.store (-current.reduction, std::memory_order_relaxed);
    *frames.getWritePointer() = current;
    frames.finishWrite();
}
