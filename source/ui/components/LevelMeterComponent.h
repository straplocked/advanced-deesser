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

#include <juce_gui_basics/juce_gui_basics.h>
#include "../../metering/MeterData.h"
#include "../../metering/PeakHoldCalculator.h"
#include "../LookAndFeel/ColourPalette.h"
#include <array>
#include <functional>

// Input, output and gain reduction as bars, with the highest values on top.
class LevelMeterComponent : public juce::Component
{
public:
    LevelMeterComponent();

    void setFrame (const MeterFrame& frame);
    void paint (juce::Graphics& g) override;
    void mouseUp (const juce::MouseEvent& e) override;

    std::function<void()> onPeakReset;

private:
    using Area = juce::Rectangle<float>;
    static float levelToY (float dB, Area area);
    void drawReadout (juce::Graphics& g, Area area, const char* name, const juce::String& value, juce::Colour colour);
    void drawLevel (juce::Graphics& g, Area area, float dB, float hold, juce::Colour colour);

    MeterFrame frame;
    std::array<PeakHoldCalculator, 2> inputHold, outputHold;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LevelMeterComponent)
};
