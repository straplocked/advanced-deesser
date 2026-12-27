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
#include "../../metering/ScrollingLevelHistory.h"
#include "../LookAndFeel/ColourPalette.h"
#include <functional>
#include <vector>

// Scrolling input, output and gain reduction. The reduction hangs from the top on
// a scale of its own (right), where the full height is the largest Range.
class LevelDisplay : public juce::Component,
                     public juce::Timer
{
public:
    enum Mode { slowDown = 0, fast, slow, infinite, off };

    explicit LevelDisplay (MeterData& meterData);
    ~LevelDisplay() override;

    void paint (juce::Graphics& g) override;
    void timerCallback() override;

    void setDisplayMode (int mode);

    /** Called for every new meter frame (this component is the only reader of the frame buffer). */
    std::function<void (const MeterFrame&)> onMeterFrame;

    /** What one pixel column shows. Columns count from the left. */
    struct Column
    {
        bool valid = false;
        ScrollingHistoryPoint point;
    };
    static std::vector<Column> makeColumns (const ScrollingLevelHistory& history, int mode, int width);

    /** The columns whose reduction gets a number: the deepest, not too close to each other. */
    static std::vector<int> findPeakLabels (const std::vector<Column>& columns, int minimumDistance, int maximumCount);

private:
    static constexpr float kRange = 48.0f;          // dB shown below full scale

    MeterData& meterData;
    ScrollingLevelHistory history;

    int displayMode = fast;

    static float levelToY (float dB, juce::Rectangle<float> area);
    static float reductionToY (float dB, juce::Rectangle<float> area);
    void drawGrid (juce::Graphics& g, juce::Rectangle<float> area);
    void drawLevels (juce::Graphics& g, juce::Rectangle<float> area, const std::vector<Column>& columns);
    void drawPeakLabels (juce::Graphics& g, juce::Rectangle<float> area, const std::vector<Column>& columns);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LevelDisplay)
};
