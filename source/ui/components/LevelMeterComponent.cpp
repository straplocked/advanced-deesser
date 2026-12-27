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

#include "LevelMeterComponent.h"
#include "../../utils/Constants.h"
#include <algorithm>
#include <pfs_core/pfs_core.h>

namespace
{
    constexpr float kLevelRange = 48.0f;        // as in the scrolling display
}

LevelMeterComponent::LevelMeterComponent()
{
    setComponentID ("meters.levels");
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    for (auto* holds : { &inputHold, &outputHold })
        for (auto& hold : *holds)
            hold.prepare ((double) Constants::kUITimerHz);
}

void LevelMeterComponent::setFrame (const MeterFrame& newFrame)
{
    frame = newFrame;
    for (size_t ch = 0; ch < 2; ++ch)
    {
        inputHold[ch].process (frame.input[ch]);
        outputHold[ch].process (frame.output[ch]);
    }
    if (isVisible())
        repaint();
}

void LevelMeterComponent::mouseUp (const juce::MouseEvent& e)
{
    if (e.mouseWasClicked() && onPeakReset)
        onPeakReset();
}

float LevelMeterComponent::levelToY (float dB, Area area)
{
    return area.getY() + area.getHeight() * juce::jlimit (0.0f, 1.0f, -dB / kLevelRange);
}

void LevelMeterComponent::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (ColourPalette::curveArea());
    g.fillRoundedRectangle (bounds, 3.0f);

    auto area = bounds.reduced (6.0f, 4.0f);
    const float peak = std::max (frame.outputPeak[0], frame.outputPeak[1]);
    drawReadout (g, area.removeFromTop (17.0f), "PEAK", peak > -99.0f ? pfs::ValueText::fixed (peak, 1) : juce::String ("---"),
                 peak > 0.0f ? ColourPalette::meterRed() : ColourPalette::textBright());
    drawReadout (g, area.removeFromTop (17.0f), "GR", pfs::ValueText::fixed (-frame.highestReduction, 1), ColourPalette::gainReduction());

    auto names = area.removeFromTop (14.0f);
    area.removeFromTop (2.0f);
    const int channels = frame.numChannels;
    const float gap = 6.0f, group = (area.getWidth() - 2.0f * gap) / 3.0f;
    auto nextGroup = [&] (const char* name)
    {
        g.setFont (pfs::Fonts::getBody (9.0f));
        g.setColour (ColourPalette::axisText());
        g.drawText (name, names.removeFromLeft (group), juce::Justification::centred);
        names.removeFromLeft (gap);
        const auto result = area.removeFromLeft (group);
        area.removeFromLeft (gap);
        return result;
    };
    auto drawPair = [&] (Area pair, const MeterFrame::Pair& levels, const std::array<PeakHoldCalculator, 2>& holds, juce::Colour colour)
    {
        const float width = pair.getWidth() / (float) channels;
        for (int ch = 0; ch < channels; ++ch)
            drawLevel (g, pair.removeFromLeft (width).withTrimmedRight (ch + 1 < channels ? 1.0f : 0.0f), levels[(size_t) ch], holds[(size_t) ch].getHold(), colour);
    };
    drawPair (nextGroup ("In"), frame.input, inputHold, ColourPalette::inputLevel());
    drawPair (nextGroup ("Out"), frame.output, outputHold, ColourPalette::outputLevel());

    const auto reduction = nextGroup ("GR");
    g.setColour (ColourPalette::background());
    g.fillRect (reduction);
    g.setColour (ColourPalette::gainReduction().withAlpha (0.85f));
    auto toY = [&] (float dB) { return reduction.getY() + reduction.getHeight() * juce::jlimit (0.0f, 1.0f, dB / Constants::kMaxRange); };
    g.fillRect (reduction.withBottom (toY (frame.reduction)));
    if (frame.highestReduction > 0.05f)
    {
        g.setColour (ColourPalette::grPeakLabel());
        g.fillRect (reduction.withY (toY (frame.highestReduction) - 0.5f).withHeight (1.0f));
    }

    g.setColour (ColourPalette::gridLine());
    g.drawRoundedRectangle (bounds, 3.0f, 0.5f);
}

void LevelMeterComponent::drawReadout (juce::Graphics& g, Area area, const char* name, const juce::String& value, juce::Colour colour)
{
    g.setFont (pfs::Fonts::getBody (9.0f));
    g.setColour (ColourPalette::axisText());
    g.drawText (name, area, juce::Justification::centredLeft);
    g.setFont (pfs::Fonts::getMono (11.0f));
    g.setColour (colour);
    g.drawText (value, area, juce::Justification::centredRight);
}

void LevelMeterComponent::drawLevel (juce::Graphics& g, Area area, float dB, float hold, juce::Colour colour)
{
    g.setColour (ColourPalette::background());
    g.fillRect (area);
    g.setColour (colour.withAlpha (0.85f));
    g.fillRect (area.withTop (levelToY (dB, area)));
    if (hold > -kLevelRange)
    {
        g.setColour (hold > 0.0f ? ColourPalette::meterRed() : ColourPalette::textBright());
        g.fillRect (area.withY (levelToY (hold, area)).withHeight (1.0f));
    }
}
