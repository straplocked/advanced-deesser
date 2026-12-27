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

#include "SibilanceDetector.h"
#include <algorithm>
#include <cmath>

namespace
{
    // Two stages with these Q make a 4th order Butterworth filter
    constexpr double kButterworth[] = { 0.54119610, 1.30656296 };

    float onePole (double ms, double rate) { return (float) (1.0 - std::exp (-1000.0 / (ms * rate))); }

    float smoothStep (float x)
    {
        x = std::clamp (x, 0.0f, 1.0f);
        return x * x * (3.0f - 2.0f * x);
    }

    // How far the band has to stand out from the voice below, in dB
    constexpr float kVowelBalance = -9.0f, kSibilantBalance = -1.0f;
}

void SibilanceDetector::prepare (double sampleRate)
{
    rate = sampleRate;
    for (auto& f : band)
        f.prepare (rate);
    for (auto& f : body)
        f.prepare (rate);
    attack = onePole (1.0, rate);
    release = onePole (12.0, rate);
    balance = onePole (4.0, rate);
    const float low = currentLow, high = currentHigh;
    currentLow = currentHigh = 0.0f;
    if (low > 0.0f)
        setBand (low, high);
    reset();
}

void SibilanceDetector::reset()
{
    for (auto& f : band)
        f.reset();
    for (auto& f : body)
        f.reset();
    bandPower = slowBandPower = bodyPower = 0.0f;
    bandSample = 0.0f;
    levelDb = -120.0f;
}

void SibilanceDetector::setBand (float lowHz, float highHz)
{
    if (lowHz == currentLow && highHz == currentHigh)
        return;

    const double top = 0.47 * rate;
    if (lowHz != currentLow)
    {
        // The body ends well below the band, so that a bright vowel counts as voice
        const double bodyTop = std::clamp (0.6 * (double) lowHz, 1200.0, 3500.0);
        for (int i = 0; i < 2; ++i)
        {
            band[(size_t) i].setParameters (pfs::FilterType::HighPass, std::min ((double) lowHz, top), kButterworth[i], 0.0);
            body[(size_t) (1 + i)].setParameters (pfs::FilterType::LowPass, bodyTop, kButterworth[i], 0.0);
        }
        body[0].setParameters (pfs::FilterType::HighPass, 150.0, 0.7071, 0.0);
    }
    if (highHz != currentHigh)
        for (int i = 0; i < 2; ++i)
            band[(size_t) (2 + i)].setParameters (pfs::FilterType::LowPass, std::min ((double) highHz, top), kButterworth[i], 0.0);

    currentLow = lowHz;
    currentHigh = highHz;
}

float SibilanceDetector::process (float key, const Settings& settings) noexcept
{
    float x = key;
    for (auto& f : band)
        x = f.processSample (x);
    bandSample = x;

    // 2 x mean square: a sine reads its peak level
    const float power = 2.0f * x * x;
    bandPower += (power > bandPower ? attack : release) * (power - bandPower);
    levelDb = 10.0f * std::log10 (bandPower + kSilence);
    const float over = levelDb - settings.threshold;

    if (! settings.vocal)
    {
        // Soft knee of 6 dB, then everything above the threshold goes, up to the range
        constexpr float knee = 6.0f;
        const float amount = over <= -0.5f * knee ? 0.0f
                           : over < 0.5f * knee   ? (over + 0.5f * knee) * (over + 0.5f * knee) / (2.0f * knee)
                                                  : over;
        return amount <= 0.0f ? 0.0f : std::tanh (amount / std::max (0.1f, settings.range));
    }

    float y = key;
    for (auto& f : body)
        y = f.processSample (y);
    bodyPower += balance * (2.0f * y * y - bodyPower);
    slowBandPower += balance * (power - slowBandPower);

    const float ratio = 10.0f * std::log10 ((slowBandPower + kSilence) / (bodyPower + kSilence));
    const float sibilance = smoothStep ((ratio - kVowelBalance) / (kSibilantBalance - kVowelBalance));
    const float loudEnough = settings.triggerOnAll ? 1.0f : smoothStep ((over + 3.0f) / 9.0f);
    const float notNoise = smoothStep ((levelDb + 78.0f) / 12.0f);      // leaves the noise floor of a recording alone
    return sibilance * loudEnough * notNoise;
}
