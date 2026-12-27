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
#include "../LookAndFeel/ColourPalette.h"
#include <pfs_core/pfs_core.h>

// Gain reduction and output as wide bars: what the mini view shows in place of
// the display.
class CompactMeters : public juce::Component
{
public:
    static constexpr int kHeight = 58;

    CompactMeters() { setComponentID ("meters.levels"); }

    void setFrame (const MeterFrame& newFrame)
    {
        frame = newFrame;
        if (isVisible())
            repaint();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (ColourPalette::curveArea());
        auto area = getLocalBounds().reduced (10, 6);
        const auto top = area.removeFromTop (area.getHeight() / 2).withTrimmedBottom (2);

        auto reduction = drawFrame (g, top, "GR", -frame.reduction);
        g.setColour (ColourPalette::gainReduction());
        g.fillRect (reduction.removeFromRight (reduction.getWidth() * juce::jlimit (0.0f, 1.0f, frame.reduction / Constants::kMaxRange)));     // falls from the right

        const size_t last = frame.numChannels > 1 ? 1 : 0;
        const auto output = drawFrame (g, area.withTrimmedTop (2), "OUT", std::max (frame.output[0], frame.output[last]));
        const float half = (output.getHeight() - 1.0f) * 0.5f;
        g.setColour (ColourPalette::outputLevel().withAlpha (0.85f));
        g.fillRect (output.withHeight (half).withWidth (output.getWidth() * position (frame.output[0])));
        g.fillRect (output.withTrimmedTop (half + 1.0f).withWidth (output.getWidth() * position (frame.output[last])));
    }

private:
    static float position (float dB) { return juce::jlimit (0.0f, 1.0f, 1.0f + dB / 48.0f); }

    static juce::Rectangle<float> drawFrame (juce::Graphics& g, juce::Rectangle<int> area, const char* name, float value)
    {
        g.setFont (pfs::Fonts::getBody (10.0f));
        g.setColour (ColourPalette::axisText());
        g.drawText (name, area.removeFromLeft (30), juce::Justification::centredLeft);
        g.setFont (pfs::Fonts::getMono (12.0f));
        g.setColour (ColourPalette::textBright());
        g.drawText (value <= Constants::kMeterMinDB ? juce::String ("---") : pfs::ValueText::fixed (value, 1),
                    area.removeFromRight (46), juce::Justification::centredRight);
        g.setColour (ColourPalette::background());
        g.fillRect (area);
        g.setColour (ColourPalette::gridLineStrong());
        g.drawRect (area);
        return area.reduced (1).toFloat();
    }

    MeterFrame frame;
};
