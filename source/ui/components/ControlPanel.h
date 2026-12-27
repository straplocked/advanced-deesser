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
#include "Knob.h"
#include "SegmentedChoice.h"
#include "SidechainDisplay.h"
#include <memory>

/** All controls: threshold and range, the band that triggers, timing and stereo, gains. */
class ControlPanel : public juce::Component
{
public:
    ControlPanel (juce::AudioProcessorValueTreeState& apvts, MIDILearnManager& midi, MeterData& meterData);

    /** Call from the window's timer. */
    void update (const MeterFrame& frame);

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    using APVTS = juce::AudioProcessorValueTreeState;

    struct Toggle
    {
        explicit Toggle (const juce::String& text) : button (text) {}
        juce::TextButton button;
        std::unique_ptr<APVTS::ButtonAttachment> attachment;
    };
    struct Choice
    {
        juce::ComboBox box;
        std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
    };
    void setup (LabelledKnob& knob, const char* parameterID, const juce::String& helpID);
    void setup (Toggle& toggle, const char* parameterID, const juce::String& helpID);
    void setup (Choice& choice, const char* parameterID, const juce::StringArray& items, const juce::String& helpID);
    juce::Rectangle<float> thresholdRing() const;

    APVTS& apvts;
    MIDILearnManager& midiLearn;

    LabelledKnob threshold, range, lookahead, stereoLink, inputGain, inputPan, outputGain, outputPan;
    SegmentedChoice detection, processing;
    SidechainDisplay sidechain;
    Toggle listenTrigger { "Listen to what triggers" }, listenSidechain { "Listen" }, external { "External" }, lookaheadOn { "On" };
    Choice linkMode, oversampling, displayMode;

    juce::Rectangle<int> oversamplingLabel, displayLabel, sidechainLabel;
    std::array<int, 3> dividers {};
    float keyLevel = -100.0f;
    float shownThreshold = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ControlPanel)
};
