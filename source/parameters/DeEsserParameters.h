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

#include <juce_audio_processors/juce_audio_processors.h>
#include "ParameterIDs.h"
#include "../utils/Constants.h"
#include <atomic>
#include <cmath>

/** The controls as the engine sees them. */
struct DeEsserParameters
{
    enum Detection { singleVocal = 0, allround };
    enum Processing { wideBand = 0, splitBand };
    enum LinkMode { midOnly = 0, sideOnly };

    float threshold = Constants::kDefaultThreshold;     // dBFS; the minimum means "everything" in Single Vocal
    float range = Constants::kDefaultRange;             // dB
    int   detection = singleVocal;
    int   processing = wideBand;
    float lowFrequency = Constants::kDefaultLowFrequency;
    float highFrequency = Constants::kDefaultHighFrequency;
    bool  lookaheadOn = true;
    float lookaheadMs = Constants::kDefaultLookahead;
    float stereoLink = 100.0f;                          // above 100: towards mid only or side only
    int   linkMode = midOnly;
    int   oversample = 0;                               // factor index
    bool  scExternal = false;
    bool  listenSidechain = false;
    bool  listenTrigger = false;
    bool  delta = false;
    float inputGain = 0.0f;
    float inputPan = 0.0f;                              // -100..100
    float outputGain = 0.0f;
    float outputPan = 0.0f;
    bool  bypass = false;
};

/** Reads the parameters from the audio thread. */
class DeEsserParameterReader
{
public:
    void init (juce::AudioProcessorValueTreeState& apvts)
    {
        using namespace ParamIDs;
        auto raw = [&] (const char* id) { return apvts.getRawParameterValue (id); };
        threshold = raw (kThreshold);          range = raw (kRange);
        detection = raw (kDetection);          processing = raw (kProcessing);
        lowFrequency = raw (kLowFrequency);    highFrequency = raw (kHighFrequency);
        lookaheadOn = raw (kLookaheadOn);      lookahead = raw (kLookahead);
        stereoLink = raw (kStereoLink);        linkMode = raw (kLinkMode);
        oversample = raw (kOversample);        scExternal = raw (kSCExternal);
        listenSidechain = raw (kListenSidechain);
        listenTrigger = raw (kListenTrigger);  delta = raw (kDelta);
        inputGain = raw (kInputGain);          inputPan = raw (kInputPan);
        outputGain = raw (kOutputGain);        outputPan = raw (kOutputPan);
        bypass = raw (kBypass);
    }

    /** Parameter ranges round to their steps with a tiny error on some processors
        (-0.0000008 dB instead of 0). At 0 the signal has to pass untouched, so
        anything closer to 0 than half a step is 0. */
    static float exactZero (float value, float step) noexcept { return std::abs (value) < 0.5f * step ? 0.0f : value; }

    DeEsserParameters read() const
    {
        auto isOn = [] (const Value* v) { return v->load() >= 0.5f; };
        DeEsserParameters p;
        p.threshold = threshold->load();
        p.range = range->load();
        p.detection = (int) detection->load();
        p.processing = (int) processing->load();
        p.lowFrequency = lowFrequency->load();
        p.highFrequency = highFrequency->load();
        p.lookaheadOn = isOn (lookaheadOn);
        p.lookaheadMs = lookahead->load();
        p.stereoLink = stereoLink->load();
        p.linkMode = (int) linkMode->load();
        p.oversample = (int) oversample->load();
        p.scExternal = isOn (scExternal);
        p.listenSidechain = isOn (listenSidechain);
        p.listenTrigger = isOn (listenTrigger);
        p.delta = isOn (delta);
        p.inputGain = exactZero (inputGain->load(), 0.01f);
        p.inputPan = exactZero (inputPan->load(), 0.1f);
        p.outputGain = exactZero (outputGain->load(), 0.01f);
        p.outputPan = exactZero (outputPan->load(), 0.1f);
        p.bypass = isOn (bypass);
        return p;
    }

private:
    using Value = std::atomic<float>;
    Value *threshold = nullptr, *range = nullptr, *detection = nullptr, *processing = nullptr,
          *lowFrequency = nullptr, *highFrequency = nullptr, *lookaheadOn = nullptr, *lookahead = nullptr,
          *stereoLink = nullptr, *linkMode = nullptr, *oversample = nullptr, *scExternal = nullptr,
          *listenSidechain = nullptr, *listenTrigger = nullptr, *delta = nullptr, *inputGain = nullptr,
          *inputPan = nullptr, *outputGain = nullptr, *outputPan = nullptr, *bypass = nullptr;
};
