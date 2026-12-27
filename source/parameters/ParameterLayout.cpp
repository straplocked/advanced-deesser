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

#include "ParameterLayout.h"
#include "ParameterIDs.h"
#include "../utils/Constants.h"

juce::AudioProcessorValueTreeState::ParameterLayout ParameterLayout::createLayout()
{
    using namespace ParamIDs;
    using namespace Constants;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto number = [&layout] (const char* id, const char* name, juce::NormalisableRange<float> range, float defaultValue, const char* unit)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, defaultValue,
                                                                 juce::AudioParameterFloatAttributes().withLabel (unit)));
    };
    auto choice = [&layout] (const char* id, const char* name, const juce::StringArray& names, int defaultIndex)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, names, defaultIndex));
    };
    auto toggle = [&layout] (const char* id, const char* name, bool defaultValue)
    {
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, defaultValue));
    };

    // Equal distances on the knob and in the display are equal intervals
    juce::NormalisableRange<float> frequency (kMinFrequency, kMaxFrequency,
        [] (float lo, float hi, float v) { return lo * std::pow (hi / lo, v); },
        [] (float lo, float hi, float f) { return std::log (f / lo) / std::log (hi / lo); },
        [] (float lo, float hi, float f) { return juce::jlimit (lo, hi, std::round (f)); });

    number (kThreshold, "Threshold", { kMinThreshold, 0.0f, 0.1f }, kDefaultThreshold, "dB");
    number (kRange, "Range", { 0.0f, kMaxRange, 0.1f }, kDefaultRange, "dB");
    choice (kDetection, "Detection", getDetectionNames(), 0);
    choice (kProcessing, "Processing", getProcessingNames(), 0);
    number (kLowFrequency, "Low Frequency", frequency, kDefaultLowFrequency, "Hz");
    number (kHighFrequency, "High Frequency", frequency, kDefaultHighFrequency, "Hz");
    toggle (kLookaheadOn, "Lookahead On", true);
    number (kLookahead, "Lookahead", { 0.0f, kMaxLookaheadMs, 0.01f }, kDefaultLookahead, "ms");
    number (kStereoLink, "Stereo Link", { 0.0f, 200.0f, 0.1f }, 100.0f, "%");
    choice (kLinkMode, "Link Mode", getLinkModeNames(), 0);
    choice (kOversample, "Oversampling", getOversamplingNames(), 0);
    toggle (kSCExternal, "External Sidechain", false);
    toggle (kListenSidechain, "Listen Sidechain", false);
    toggle (kListenTrigger, "Listen Trigger", false);
    toggle (kDelta, "Delta", false);
    number (kInputGain, "Input Gain", { -kMaxGain, kMaxGain, 0.01f }, 0.0f, "dB");
    number (kInputPan, "Input Pan", { -100.0f, 100.0f, 0.1f }, 0.0f, "%");
    number (kOutputGain, "Output Gain", { -kMaxGain, kMaxGain, 0.01f }, 0.0f, "dB");
    number (kOutputPan, "Output Pan", { -100.0f, 100.0f, 0.1f }, 0.0f, "%");
    choice (kDisplayMode, "Display Mode", getDisplayModeNames(), 1);
    toggle (kBypass, "Bypass", false);
    toggle (kCompactMode, "Mini View", false);
    return layout;
}
