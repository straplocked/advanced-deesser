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

#include "SidechainDisplay.h"
#include "../../parameters/ParameterIDs.h"
#include "../../utils/Constants.h"
#include <algorithm>
#include <cmath>

SidechainDisplay::SidechainDisplay (juce::AudioProcessorValueTreeState& apvts, MeterData& md)
    : lowParameter (*apvts.getParameter (ParamIDs::kLowFrequency)),
      highParameter (*apvts.getParameter (ParamIDs::kHighFrequency)),
      lowAttachment (lowParameter, [this] (float v) { low = v; repaint(); }),
      highAttachment (highParameter, [this] (float v) { high = v; repaint(); }),
      meterData (md)
{
    setComponentID ("sidechain.display");
    style.accent = ColourPalette::gainReduction();
    style.trails = false;
    visualiser.prepare (kPoints, -96.0f, -12.0f);
    visualiser.setSmoothing (0.75f);
    lowAttachment.sendInitialUpdate();
    highAttachment.sendInitialUpdate();
    meterData.readKey ([] (float) {});      // from before the window opened
}

//==============================================================================
void SidechainDisplay::prepareTransform (double sampleRate)
{
    transformRate = sampleRate;
    const int order = sampleRate > 50000.0 ? (sampleRate > 100000.0 ? 13 : 12) : 11;       // about 23 Hz per bin
    transform = std::make_unique<juce::dsp::FFT> (order);
    const auto size = (size_t) transform->getSize();
    window.resize (size);
    juce::dsp::WindowingFunction<float>::fillWindowingTables (window.data(), size, juce::dsp::WindowingFunction<float>::hann, false);
    samples.assign (size, 0.0f);
    data.assign (2 * size, 0.0f);
    writePosition = 0;
}

void SidechainDisplay::update (float reduction)
{
    if (const double rate = meterData.getSampleRate(); rate != transformRate)
        prepareTransform (rate);

    bool anything = false;
    meterData.readKey ([&] (float x)
    {
        samples[writePosition] = x;
        writePosition = (writePosition + 1) % samples.size();
        anything = true;
    });
    if (! isVisible() || (! anything && reduction == shownReduction))
        return;
    shownReduction = reduction;
    if (anything)
        analyse();
    visualiser.tick (1.0f / (float) Constants::kUITimerHz);
    repaint();
}

void SidechainDisplay::analyse()
{
    const size_t size = samples.size();
    std::fill (data.begin(), data.end(), 0.0f);
    for (size_t i = 0; i < size; ++i)
        data[i] = window[i] * samples[(writePosition + i) % size];
    transform->performFrequencyOnlyForwardTransform (data.data(), true);

    // Every point shows the loudest bin of its stretch. +4.5 dB per octave
    // around 1 kHz, so that a voice looks about level.
    const float binWidth = (float) transformRate / (float) size, scale = 4.0f / (float) size;
    const float ratio = kRightHz / kLeftHz;
    for (int i = 0; i < kPoints; ++i)
    {
        const float centre = kLeftHz * std::pow (ratio, (float) i / (kPoints - 1));
        const float half = std::pow (ratio, 0.5f / (kPoints - 1));
        const float first = centre / half / binWidth, last = centre * half / binWidth;
        float magnitude = 0.0f;
        if (last - first < 1.0f)
        {
            const float at = std::min (centre / binWidth, (float) (size / 2 - 1));
            const auto bin = (size_t) at;
            magnitude = data[bin] + (at - (float) bin) * (data[bin + 1] - data[bin]);
        }
        else
        {
            for (auto bin = (size_t) std::ceil (first); bin <= (size_t) last && bin <= size / 2; ++bin)
                magnitude = std::max (magnitude, data[bin]);
        }
        points[(size_t) i] = 20.0f * std::log10 (magnitude * scale + 1.0e-6f) + 4.5f * std::log2 (centre / 1000.0f);
    }
    visualiser.pushFrame (points.data(), kPoints);
}

//==============================================================================
juce::Rectangle<float> SidechainDisplay::plotArea() const
{
    return getLocalBounds().toFloat().reduced (1.0f).withTrimmedBottom (16.0f);
}

float SidechainDisplay::frequencyToX (float hz) const
{
    const auto area = plotArea();
    return area.getX() + area.getWidth() * std::log (hz / kLeftHz) / std::log (kRightHz / kLeftHz);
}

float SidechainDisplay::xToFrequency (float x) const
{
    const auto area = plotArea();
    return kLeftHz * std::pow (kRightHz / kLeftHz, (x - area.getX()) / area.getWidth());
}

void SidechainDisplay::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto area = plotArea();
    g.setColour (ColourPalette::curveArea());
    g.fillRoundedRectangle (bounds, 3.0f);

    g.setFont (pfs::Fonts::getBody (9.0f));
    for (float hz : { 500.0f, 1000.0f, 2000.0f, 4000.0f, 8000.0f, 16000.0f })
    {
        const float x = frequencyToX (hz);
        g.setColour (ColourPalette::gridLineStrong());
        g.fillRect (x - 0.5f, area.getY(), 1.0f, area.getHeight());
        g.setColour (ColourPalette::axisText());
        const auto text = hz < 1000.0f ? juce::String ((int) hz) : juce::String ((int) (hz / 1000.0f)) + "k";
        g.drawText (text, juce::Rectangle<float> (juce::jmax (area.getX() + 2.0f, x - 20.0f), area.getBottom() + 1.0f, 40.0f, 14.0f),
                    hz < 600.0f ? juce::Justification::centredLeft : juce::Justification::centred);
    }

    const float lowX = frequencyToX (low), highX = frequencyToX (std::max (low, high));
    const auto band = area.withLeft (lowX).withRight (highX);
    const float glow = juce::jlimit (0.0f, 1.0f, shownReduction / 9.0f);
    g.setColour (ColourPalette::gainReduction().withAlpha (0.07f + 0.25f * glow + (hovered == Part::band ? 0.04f : 0.0f)));
    g.fillRect (band);

    {
        const juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (area.toNearestInt());
        visualiser.paint (g, area, style);
        // Outside the band nothing triggers: step back
        g.setColour (ColourPalette::curveArea().withAlpha (0.55f));
        g.fillRect (area.withRight (lowX));
        g.fillRect (area.withLeft (highX));
    }

    auto drawEdge = [&] (float x, float hz, bool isLow)
    {
        const auto part = isLow ? Part::low : Part::high;
        const bool active = hovered == part || dragged == part || dragged == Part::band;
        g.setColour (active ? ColourPalette::textBright() : ColourPalette::gainReduction());
        g.fillRect (x - 0.75f, area.getY(), 1.5f, area.getHeight());
        g.fillRoundedRectangle (x - 3.0f, area.getCentreY() - 13.0f, 6.0f, 26.0f, 3.0f);

        const juce::String text = hz >= 9950.0f ? pfs::ValueText::fixed (hz / 1000.0f, 1) + "k" : juce::String (juce::roundToInt (hz));
        // Outside the band, or inside it where there is no room
        constexpr float width = 44.0f;
        const bool left = isLow || x + width + 4.0f > area.getRight();
        const auto label = juce::Rectangle<float> (left ? x - width - 4.0f : x + 4.0f, area.getY() + 4.0f, width, 15.0f);
        g.setColour (ColourPalette::controlBar().withAlpha (0.8f));
        g.fillRoundedRectangle (label, 3.0f);
        g.setFont (pfs::Fonts::getMono (10.5f));
        g.setColour (ColourPalette::textBright());
        g.drawText (text, label, juce::Justification::centred);
    };
    drawEdge (lowX, low, true);
    drawEdge (highX, high, false);

    g.setColour (ColourPalette::gridLineStrong());
    g.drawRoundedRectangle (bounds.reduced (0.5f), 3.0f, 1.0f);
}

//==============================================================================
SidechainDisplay::Part SidechainDisplay::partAt (juce::Point<float> position) const
{
    constexpr float reach = 8.0f;
    const float toLow = std::abs (position.x - frequencyToX (low)), toHigh = std::abs (position.x - frequencyToX (high));
    if (std::min (toLow, toHigh) <= reach)
    {
        if (std::abs (toLow - toHigh) < 1.0f)       // on top of each other: the one that has room to move
            return high > 0.5f * (Constants::kMinFrequency + Constants::kMaxFrequency) ? Part::low : Part::high;
        return toLow < toHigh ? Part::low : Part::high;
    }
    return position.x > frequencyToX (low) && position.x < frequencyToX (high) ? Part::band : Part::none;
}

void SidechainDisplay::setHovered (Part part)
{
    if (std::exchange (hovered, part) == part)
        return;
    setMouseCursor (part == Part::none   ? juce::MouseCursor::NormalCursor
                    : part == Part::band ? juce::MouseCursor::DraggingHandCursor
                                         : juce::MouseCursor::LeftRightResizeCursor);
    repaint();
}

void SidechainDisplay::mouseMove (const juce::MouseEvent& e) { setHovered (partAt (e.position)); }
void SidechainDisplay::mouseExit (const juce::MouseEvent&)   { setHovered (Part::none); }

void SidechainDisplay::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        return;
    dragged = partAt (e.position);
    dragStartLow = low;
    dragStartHigh = high;
    if (dragged == Part::low || dragged == Part::band)
        lowAttachment.beginGesture();
    if (dragged == Part::high || dragged == Part::band)
        highAttachment.beginGesture();
}

void SidechainDisplay::mouseDrag (const juce::MouseEvent& e)
{
    if (dragged == Part::none)
        return;
    const float distance = (float) e.getDistanceFromDragStartX() * (e.mods.isShiftDown() ? 0.2f : 1.0f);
    float factor = xToFrequency (plotArea().getX() + distance) / kLeftHz;
    if (dragged == Part::band)      // keeps its width
        factor = juce::jlimit (Constants::kMinFrequency / dragStartLow, Constants::kMaxFrequency / dragStartHigh, factor);

    if (dragged != Part::high)
        lowAttachment.setValueAsPartOfGesture (juce::jlimit (Constants::kMinFrequency, dragged == Part::low ? high : Constants::kMaxFrequency, dragStartLow * factor));
    if (dragged != Part::low)
        highAttachment.setValueAsPartOfGesture (juce::jlimit (dragged == Part::high ? low : Constants::kMinFrequency, Constants::kMaxFrequency, dragStartHigh * factor));
}

void SidechainDisplay::mouseUp (const juce::MouseEvent& e)
{
    if (dragged == Part::low || dragged == Part::band)
        lowAttachment.endGesture();
    if (dragged == Part::high || dragged == Part::band)
        highAttachment.endGesture();
    dragged = Part::none;
    setHovered (partAt (e.position));
    repaint();
}

void SidechainDisplay::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto part = partAt (e.position);
    if (part == Part::low || part == Part::band)
        lowAttachment.setValueAsCompleteGesture (Constants::kDefaultLowFrequency);
    if (part == Part::high || part == Part::band)
        highAttachment.setValueAsCompleteGesture (Constants::kDefaultHighFrequency);
}
