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

#include "LevelDisplay.h"
#include "../../utils/Constants.h"
#include <algorithm>
#include <cmath>
#include <pfs_core/pfs_core.h>

LevelDisplay::LevelDisplay (MeterData& md)
    : meterData (md)
{
    meterData.readHistory ([] (const ScrollingHistoryPoint&) {});      // from before the window opened
    startTimerHz (Constants::kUITimerHz);
}

LevelDisplay::~LevelDisplay()
{
    stopTimer();
}

void LevelDisplay::timerCallback()
{
    const auto before = history.getNumPushed();
    meterData.readHistory ([this] (const ScrollingHistoryPoint& point) { history.push (point); });

    MeterFrame frame;
    if (meterData.readFrame (frame) && onMeterFrame)
        onMeterFrame (frame);

    if (displayMode != off && history.getNumPushed() != before && isVisible())
        repaint();
}

void LevelDisplay::setDisplayMode (int mode)
{
    if (std::exchange (displayMode, mode) != mode)
        repaint();
}

float LevelDisplay::reductionToY (float dB, juce::Rectangle<float> area)
{
    return area.getY() + area.getHeight() * juce::jlimit (0.0f, 1.0f, -dB / Constants::kMaxRange);
}

std::vector<LevelDisplay::Column> LevelDisplay::makeColumns (const ScrollingLevelHistory& history, int mode, int width)
{
    std::vector<Column> columns ((size_t) std::max (0, width));
    if (width <= 0 || mode == off)
        return columns;

    if (mode == infinite)
    {
        // Everything since the reset, stretched only once it no longer fits
        const int size = history.getOverviewSize();
        const double step = std::max (1.0, (double) size / width);
        for (int x = 0; x < width; ++x)
        {
            const int from = (int) (x * step), to = std::min (size, std::max (from + 1, (int) ((x + 1) * step)));
            if (from >= size)
                break;
            auto& column = columns[(size_t) x];
            column = { true, history.getOverviewPoint (from) };
            for (int i = from + 1; i < to; ++i)
                column.point.merge (history.getOverviewPoint (i));
        }
        return columns;
    }

    if (mode == slowDown)
    {
        // Starts as fast as Fast on the right and slows down on its way to the
        // left, where two minutes ago is
        constexpr double curve = 4.0;
        const double scale = (double) ScrollingLevelHistory::kRecentSize / (std::exp (curve) - 1.0);
        auto age = [&] (int fromRight) { return (int64_t) std::llround (scale * (std::exp (curve * fromRight / width) - 1.0)); };
        for (int i = 0; i < width; ++i)
        {
            auto& column = columns[(size_t) (width - 1 - i)];
            column.valid = history.getRecent (age (i), age (i + 1), column.point);
        }
        return columns;
    }

    // Columns start at fixed moments, so that peaks keep their shape as they move
    const int64_t step = mode == slow ? 4 : 1;
    const int64_t total = history.getNumPushed();
    const int64_t newest = total - total % step;            // start of the newest column
    for (int i = 0; i < width; ++i)
    {
        const int64_t start = newest - i * step, end = std::min (total, start + step);
        if (start < 0)
            break;
        if (end <= start)
            continue;
        auto& column = columns[(size_t) (width - 1 - i)];
        column.valid = history.getRecent (total - end, total - start, column.point);
    }
    return columns;
}

std::vector<int> LevelDisplay::findPeakLabels (const std::vector<Column>& columns, int minimumDistance, int maximumCount)
{
    std::vector<int> candidates;
    const int size = (int) columns.size();
    auto reduction = [&] (int x) { return x >= 0 && x < size && columns[(size_t) x].valid ? columns[(size_t) x].point.gainReduction : 0.0f; };
    for (int x = 0; x < size; ++x)
        if (reduction (x) < -0.5f && reduction (x) < reduction (x - 1) && reduction (x) <= reduction (x + 1))
            candidates.push_back (x);

    std::stable_sort (candidates.begin(), candidates.end(), [&] (int a, int b) { return reduction (a) < reduction (b); });

    std::vector<int> chosen;
    for (int x : candidates)
    {
        if ((int) chosen.size() >= maximumCount)
            break;
        if (std::none_of (chosen.begin(), chosen.end(), [&] (int other) { return std::abs (other - x) < minimumDistance; }))
            chosen.push_back (x);
    }
    return chosen;
}

float LevelDisplay::levelToY (float dB, juce::Rectangle<float> area)
{
    return area.getY() + area.getHeight() * juce::jlimit (0.0f, 1.0f, -dB / kRange);
}

void LevelDisplay::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    g.setColour (ColourPalette::curveArea());
    g.fillRect (bounds);
    g.setColour (ColourPalette::screenShadow());
    g.drawRect (bounds, 1.0f);
    g.setColour (ColourPalette::screenHighlight());
    g.drawLine (bounds.getX() + 1.0f, bounds.getBottom() - 0.5f, bounds.getRight() - 1.0f, bounds.getBottom() - 0.5f, 0.5f);

    const auto area = bounds.withTrimmedLeft (34.0f).withTrimmedRight (30.0f).reduced (1.0f, 1.0f);     // scales on both sides
    drawGrid (g, area);
    if (displayMode == off)
        return;

    const auto columns = makeColumns (history, displayMode, (int) area.getWidth());
    drawLevels (g, area, columns);
    drawPeakLabels (g, area, columns);
}

void LevelDisplay::drawGrid (juce::Graphics& g, juce::Rectangle<float> area)
{
    g.setFont (pfs::Fonts::getBody (9.0f));
    for (float db = 0.0f; db > -kRange; db -= 6.0f)
    {
        const float y = levelToY (db, area);
        g.setColour (juce::roundToInt (db) % 12 == 0 ? ColourPalette::gridLineStrong() : ColourPalette::gridLine());
        g.drawLine (area.getX(), y, area.getRight(), y, 0.5f);

        g.setColour (ColourPalette::axisText());
        const float labelY = juce::jlimit (area.getY(), area.getBottom() - 13.0f, y - 7.0f);
        g.drawText (juce::String (juce::roundToInt (db)), juce::Rectangle<float> (area.getX() - 34.0f, labelY, 30.0f, 14.0f),
                    juce::Justification::centredRight);
        g.setColour (ColourPalette::gainReduction().withAlpha (0.8f));
        g.drawText (pfs::ValueText::fixed (db * Constants::kMaxRange / kRange, 0), juce::Rectangle<float> (area.getRight() + 5.0f, labelY, 26.0f, 14.0f),
                    juce::Justification::centredLeft);
    }
}

void LevelDisplay::drawLevels (juce::Graphics& g, juce::Rectangle<float> area, const std::vector<Column>& columns)
{
    // One fill call per colour instead of one per column and layer
    juce::RectangleList<float> input, output, reduction, reductionEdge;
    for (auto* list : { &input, &output, &reduction, &reductionEdge })
        list->ensureStorageAllocated ((int) columns.size());

    const float bottom = area.getBottom(), top = area.getY();
    float lastEdge = top;
    for (size_t i = 0; i < columns.size(); ++i)
    {
        if (! columns[i].valid)
            continue;
        const auto& point = columns[i].point;
        const float x = area.getX() + (float) i;
        const float inY = levelToY (point.inputLevel, area), outY = levelToY (point.outputLevel, area);
        if (inY < bottom)
            input.addWithoutMerging ({ x, inY, 1.0f, bottom - inY });
        if (outY < bottom)
            output.addWithoutMerging ({ x, outY, 1.0f, bottom - outY });
        if (point.gainReduction < -0.01f)
        {
            const float y = reductionToY (point.gainReduction, area);
            reduction.addWithoutMerging ({ x, top, 1.0f, y - top });
            const float from = std::min (lastEdge, y), to = std::max (lastEdge, y);
            reductionEdge.addWithoutMerging ({ x, from - 0.5f, 1.0f, to - from + 1.0f });
            lastEdge = y;
        }
        else
        {
            lastEdge = top;
        }
    }

    // Fading towards the bottom keeps the grid readable behind dense material
    auto fade = [&] (juce::Colour colour, float atTop, float atBottom)
    {
        g.setGradientFill (juce::ColourGradient::vertical (colour.withAlpha (atTop), top, colour.withAlpha (atBottom), bottom));
    };
    fade (ColourPalette::inputLevel(), 0.4f, 0.1f);
    g.fillRectList (input);
    fade (ColourPalette::outputLevel(), 0.45f, 0.12f);
    g.fillRectList (output);
    g.setColour (ColourPalette::gainReduction().withAlpha (0.35f));
    g.fillRectList (reduction);
    g.setColour (ColourPalette::gainReduction());
    g.fillRectList (reductionEdge);
}

void LevelDisplay::drawPeakLabels (juce::Graphics& g, juce::Rectangle<float> area, const std::vector<Column>& columns)
{
    constexpr float width = 38.0f, height = 15.0f;
    g.setFont (pfs::Fonts::getBold (10.0f));
    for (int index : findPeakLabels (columns, 64, 10))
    {
        const float reduction = columns[(size_t) index].point.gainReduction;
        const float x = area.getX() + (float) index + 0.5f, y = reductionToY (reduction, area);
        const float labelX = juce::jlimit (area.getX(), area.getRight() - width, x - width * 0.5f);
        const float labelY = std::min (y + 4.0f, area.getBottom() - height);
        const juce::Rectangle<float> label (labelX, labelY, width, height);

        g.setColour (ColourPalette::controlBar().withAlpha (0.8f));
        g.fillRoundedRectangle (label, 3.0f);
        g.setColour (ColourPalette::grPeakLabel());
        g.drawText (pfs::ValueText::fixed (reduction, 1), label, juce::Justification::centred, false);
        g.fillEllipse (x - 2.0f, y - 2.0f, 4.0f, 4.0f);
    }
}
