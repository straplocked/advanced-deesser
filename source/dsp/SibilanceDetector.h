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

#include <pfs_core/pfs_core.h>
#include <array>

/**
 * Decides how much one channel should be de-essed, sample by sample.
 *
 * The key signal passes the band filter (24 dB/oct on both sides); its level
 * is compared with the threshold.
 *
 * Allround: that is all, so any signal in the band triggers.
 * Single Vocal: the band also has to stand out from the voice below it. An "s"
 * is noise with nearly all of its energy up high, a vowel has 20 dB or more
 * below. How far the balance tips decides how much of the reduction is
 * applied, so quiet and loud "s" sounds are recognised alike.
 *
 * The result is a depth of 0 to 1: the share of the Range to take away.
 */
class SibilanceDetector
{
public:
    struct Settings
    {
        float threshold = -36.0f;       // dB; peak level of a sine
        bool  triggerOnAll = false;     // Single Vocal at the lowest threshold: no level is too low
        bool  vocal = true;
        float range = 6.0f;             // Allround: the reduction grows up to this
    };

    void prepare (double sampleRate);
    void reset();

    /** Real-time safe. Cheap when nothing changed. */
    void setBand (float lowHz, float highHz);

    /** Returns the depth for this key sample. */
    float process (float key, const Settings& settings) noexcept;

    /** The last key sample behind the band filter (for listening). */
    float getBandSample() const noexcept { return bandSample; }
    /** The level compared with the threshold, in dB. */
    float getLevelDb() const noexcept { return levelDb; }

private:
    static constexpr float kSilence = 1.0e-12f;

    double rate = 48000.0;
    float currentLow = 0.0f, currentHigh = 0.0f;
    std::array<pfs::SVFFilter, 4> band;         // high-pass x 2, low-pass x 2
    std::array<pfs::SVFFilter, 3> body;         // the voice below: high-pass, low-pass x 2

    float bandPower = 0.0f, slowBandPower = 0.0f, bodyPower = 0.0f;
    float attack = 0.02f, release = 0.002f, balance = 0.005f;
    float bandSample = 0.0f, levelDb = -120.0f;
};
