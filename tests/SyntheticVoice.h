/*
 * Advanced De-Esser - Open-source de-esser plugin
 * Copyright (C) 2026 Advanced De-Esser contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 */

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

/**
 * Something like a voice: half-second words that start with an "s" (noise
 * above 5 kHz, 0.12 s) and go on with a vowel (harmonics with three formants).
 */
class SyntheticVoice
{
public:
    static constexpr double kWord = 0.5, kSibilant = 0.12, kVowelStart = 0.16, kVowelEnd = 0.44;

    explicit SyntheticVoice (double sampleRate) : rate (sampleRate) {}

    float next()
    {
        const double t = (double) position++ / rate;
        const double inWord = std::fmod (t, kWord);
        const int word = (int) (t / kWord);

        // Noise through two one-pole high-passes at 5.5 kHz
        const float c = (float) std::exp (-juce::MathConstants<double>::twoPi * 5500.0 / rate);
        float noise = random.nextFloat() * 2.0f - 1.0f;
        for (auto& s : state)
        {
            s = c * s + (1.0f - c) * noise;
            noise -= s;
        }
        const float sibilant = 0.35f * noise * window (inWord, 0.0, kSibilant, 0.012);

        // Vowels: every word on another note and with other formants
        static constexpr double notes[] = { 147.0, 165.0, 196.0, 165.0, 131.0, 147.0 };
        static constexpr double formants[][3] = { { 730, 1090, 2440 }, { 270, 2290, 3010 }, { 570, 840, 2410 }, { 530, 1840, 2480 } };
        const double f0 = notes[word % 6];
        phase += f0 / rate;
        phase -= std::floor (phase);
        double vowel = 0.0;
        for (int k = 1; k * f0 < 9000.0 && k * f0 < 0.45 * rate; ++k)
        {
            double gain = 0.0;
            for (int f = 0; f < 3; ++f)
            {
                const double distance = (k * f0 - formants[word % 4][f]) / (90.0 + 40.0 * f);
                gain += (f == 0 ? 1.0 : f == 1 ? 0.5 : 0.25) / (1.0 + distance * distance);
            }
            vowel += gain * std::sin (juce::MathConstants<double>::twoPi * k * phase);
        }
        return sibilant + (float) (0.22 * vowel) * window (inWord, kVowelStart, kVowelEnd, 0.03);
    }

private:
    static float window (double t, double start, double end, double fade)
    {
        const double in = juce::jlimit (0.0, 1.0, (t - start) / fade), out = juce::jlimit (0.0, 1.0, (end - t) / fade);
        const double x = juce::jmin (in, out);
        return (float) (x * x * (3.0 - 2.0 * x));
    }

    double rate, phase = 0.0;
    long long position = 0;
    float state[2] {};
    juce::Random random { 7 };
};
