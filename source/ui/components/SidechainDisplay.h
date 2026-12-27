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
#include <juce_dsp/juce_dsp.h>
#include <pfs_core/pfs_core.h>
#include "../../metering/MeterData.h"
#include "../LookAndFeel/ColourPalette.h"
#include <vector>

/**
 * The spectrum the detector hears, with the band that triggers on top of it.
 * Drag an edge, or the band to move both. Double-click goes back to the
 * default, Shift is fine.
 */
class SidechainDisplay : public juce::Component
{
public:
    SidechainDisplay (juce::AudioProcessorValueTreeState& apvts, MeterData& meterData);

    /** Reads new audio; call from the window's timer. `reduction`: in dB, lights up the band. */
    void update (float reduction);

    void paint (juce::Graphics& g) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;

private:
    enum class Part { none, low, high, band };
    static constexpr float kLeftHz = 500.0f, kRightHz = 22000.0f;
    static constexpr int kPoints = 200;

    juce::Rectangle<float> plotArea() const;
    float frequencyToX (float hz) const;
    float xToFrequency (float x) const;
    Part partAt (juce::Point<float> position) const;
    void setHovered (Part part);
    void prepareTransform (double sampleRate);
    void analyse();

    juce::RangedAudioParameter& lowParameter;
    juce::RangedAudioParameter& highParameter;
    juce::ParameterAttachment lowAttachment, highAttachment;
    MeterData& meterData;

    float low = 5000.0f, high = 14000.0f;
    float shownReduction = 0.0f;
    Part hovered = Part::none, dragged = Part::none;
    float dragStartLow = 0.0f, dragStartHigh = 0.0f;

    double transformRate = 0.0;
    std::unique_ptr<juce::dsp::FFT> transform;
    std::vector<float> window, samples, data;
    std::vector<float> points = std::vector<float> ((size_t) kPoints, -100.0f);
    size_t writePosition = 0;
    pfs::SpectrumVisualiser visualiser;
    pfs::SpectrumVisualiser::Style style;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SidechainDisplay)
};
