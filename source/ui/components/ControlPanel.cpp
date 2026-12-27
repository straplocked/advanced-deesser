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

#include "ControlPanel.h"
#include "../../parameters/ParameterIDs.h"
#include "../../utils/Constants.h"
#include <pfs_core/pfs_core.h>

namespace
{
    juce::String decibels (double v)
    {
        return pfs::ValueText::fixed (v, 1) + " dB";
    }

    juce::String thresholdText (double v)
    {
        return v <= Constants::kMinThreshold ? juce::String (juce::CharPointer_UTF8 ("-\xe2\x88\x9e dB")) : decibels (v);
    }

    juce::String gainText (double v)
    {
        const auto text = decibels (v);
        return (v >= 0.05 ? "+" : "") + text;
    }

    juce::String panText (double v)
    {
        const int percent = juce::roundToInt (std::abs (v));
        return percent == 0 ? juce::String ("C") : juce::String (percent) + (v < 0.0 ? " L" : " R");
    }

    // Past 100 % the other half of the way goes to the middle or the side
    juce::String linkText (double v)
    {
        return v <= 100.0 ? pfs::ValueText::fixed (v, 0) + "%" : "M/S " + pfs::ValueText::fixed (v - 100.0, 0) + "%";
    }
}

ControlPanel::ControlPanel (APVTS& state, MIDILearnManager& midi, MeterData& meterData)
    : apvts (state), midiLearn (midi),
      threshold   ("Threshold", thresholdText),
      range       ("Range", decibels),
      lookahead   ("Lookahead", [] (double v) { return pfs::ValueText::fixed (v, 1) + " ms"; }),
      stereoLink  ("Stereo Link", linkText),
      inputGain   ("Input", gainText),
      inputPan    ("In Pan", panText),
      outputGain  ("Output", gainText),
      outputPan   ("Out Pan", panText),
      detection   (state, ParamIDs::kDetection, ParamIDs::getDetectionNames(), "controls.detection"),
      processing  (state, ParamIDs::kProcessing, ParamIDs::getProcessingNames(), "controls.processing"),
      sidechain   (state, meterData)
{
    setup (threshold, ParamIDs::kThreshold, "controls.threshold");
    setup (range, ParamIDs::kRange, "controls.range");
    setup (lookahead, ParamIDs::kLookahead, "controls.lookahead");
    setup (stereoLink, ParamIDs::kStereoLink, "controls.stereoLink");
    setup (inputGain, ParamIDs::kInputGain, "controls.inputGain");
    setup (inputPan, ParamIDs::kInputPan, "controls.inputPan");
    setup (outputGain, ParamIDs::kOutputGain, "controls.outputGain");
    setup (outputPan, ParamIDs::kOutputPan, "controls.outputPan");
    Knob::linkInReverse (inputGain.knob, outputGain.knob);

    for (juce::Component* c : std::initializer_list<juce::Component*> { &detection, &processing, &sidechain })
        addAndMakeVisible (c);
    setup (listenTrigger, ParamIDs::kListenTrigger, "controls.listenTrigger");
    setup (listenSidechain, ParamIDs::kListenSidechain, "sidechain.listen");
    setup (external, ParamIDs::kSCExternal, "sidechain.external");
    setup (lookaheadOn, ParamIDs::kLookaheadOn, "controls.lookaheadOn");
    setup (linkMode, ParamIDs::kLinkMode, ParamIDs::getLinkModeNames(), "controls.linkMode");
    setup (oversampling, ParamIDs::kOversample, ParamIDs::getOversamplingNames(), "controls.oversampling");
    setup (displayMode, ParamIDs::kDisplayMode, ParamIDs::getDisplayModeNames(), "controls.displayMode");
}

void ControlPanel::setup (LabelledKnob& knob, const char* parameterID, const juce::String& helpID)
{
    knob.attach (apvts, parameterID, midiLearn, helpID);
    addAndMakeVisible (knob);
}

void ControlPanel::setup (Toggle& toggle, const char* parameterID, const juce::String& helpID)
{
    auto& button = toggle.button;
    button.setComponentID (helpID);
    button.setClickingTogglesState (true);
    button.setColour (juce::TextButton::textColourOffId, ColourPalette::textDim());
    button.setColour (juce::TextButton::buttonOnColourId, ColourPalette::gainReduction().withAlpha (0.3f));
    button.setColour (juce::TextButton::textColourOnId, ColourPalette::textBright());
    addAndMakeVisible (button);
    toggle.attachment = std::make_unique<APVTS::ButtonAttachment> (apvts, parameterID, button);
}

void ControlPanel::setup (Choice& choice, const char* parameterID, const juce::StringArray& items, const juce::String& helpID)
{
    choice.box.addItemList (items, 1);
    choice.box.setJustificationType (juce::Justification::centred);
    choice.box.setComponentID (helpID);
    addAndMakeVisible (choice.box);
    choice.attachment = std::make_unique<APVTS::ComboBoxAttachment> (apvts, parameterID, choice.box);
}

void ControlPanel::update (const MeterFrame& frame)
{
    sidechain.update (frame.reduction);

    // Step back while they have nothing to do
    linkMode.box.setAlpha (stereoLink.knob.getValue() > 100.0 ? 1.0f : 0.45f);
    const float timing = lookaheadOn.button.getToggleState() ? 1.0f : 0.45f;
    lookahead.setAlpha (timing);
    oversampling.box.setAlpha (timing);

    const float now = (float) threshold.knob.getValue();
    if (std::abs (frame.keyLevel - keyLevel) > 0.05f || now != shownThreshold)
    {
        keyLevel = frame.keyLevel;
        shownThreshold = now;
        repaint (thresholdRing().expanded (6.0f).toNearestInt());
    }
}

juce::Rectangle<float> ControlPanel::thresholdRing() const
{
    const auto area = getLocalArea (&threshold, threshold.knob.getBounds()).toFloat();
    const float size = juce::jmin (area.getWidth(), area.getHeight());
    return area.withSizeKeepingCentre (size, size);
}

void ControlPanel::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (ColourPalette::panelTop(), 0, bounds.getY(), ColourPalette::panelBottom(), 0, bounds.getBottom(), false));
    g.fillRect (bounds);
    g.setColour (ColourPalette::bevelLight());
    g.fillRect (bounds.withHeight (1.0f));

    g.setColour (ColourPalette::gridLineStrong());
    for (int x : dividers)
        g.fillRect ((float) x, 12.0f, 1.0f, bounds.getHeight() - 24.0f);

    // The level the threshold is compared with, on the knob's own scale
    const auto ring = thresholdRing();
    const auto rotary = threshold.knob.getRotaryParameters();
    auto angle = [&] (float dB)
    {
        const float position = juce::jlimit (0.0f, 1.0f, (dB - Constants::kMinThreshold) / -Constants::kMinThreshold);
        return rotary.startAngleRadians + position * (rotary.endAngleRadians - rotary.startAngleRadians);
    };
    auto arc = [&] (float from, float to, juce::Colour colour)
    {
        if (to <= from)
            return;
        juce::Path path;
        const float radius = ring.getWidth() * 0.5f - 1.5f;
        path.addCentredArc (ring.getCentreX(), ring.getCentreY(), radius, radius, 0.0f, from, to, true);
        g.setColour (colour);
        g.strokePath (path, juce::PathStrokeType (3.0f));
    };
    const float level = angle (keyLevel), knob = angle (shownThreshold);
    arc (rotary.startAngleRadians, rotary.endAngleRadians, ColourPalette::knobBackground());
    arc (rotary.startAngleRadians, juce::jmin (level, knob), ColourPalette::inputLevel());
    arc (knob, level, ColourPalette::gainReduction());

    g.setFont (pfs::Fonts::getBody (10.0f));
    g.setColour (ColourPalette::textDim());
    g.drawText ("Oversampling", oversamplingLabel, juce::Justification::centredLeft);
    g.drawText ("Display", displayLabel, juce::Justification::centredLeft);
    g.drawText ("Sidechain", sidechainLabel, juce::Justification::centredLeft);
}

void ControlPanel::resized()
{
    constexpr int row = 24, gap = 8;
    auto area = getLocalBounds().reduced (14, 10);

    // Gains on the right, then timing and stereo
    auto gains = area.removeFromRight (160);
    area.removeFromRight (12);
    dividers[2] = area.getRight();
    area.removeFromRight (12);
    auto timing = area.removeFromRight (180);
    area.removeFromRight (12);
    dividers[1] = area.getRight();
    area.removeFromRight (12);
    auto detect = area.removeFromLeft (252);
    area.removeFromLeft (12);
    dividers[0] = area.getX();
    area.removeFromLeft (12);

    // Threshold and range over the detection mode
    listenTrigger.button.setBounds (detect.removeFromBottom (row));
    detect.removeFromBottom (gap);
    detection.setBounds (detect.removeFromBottom (row));
    detect.removeFromBottom (gap);
    threshold.setBounds (detect.removeFromLeft (150).reduced (0, 2));
    range.setBounds (detect.withSizeKeepingCentre (detect.getWidth(), 112));

    // The band
    auto under = area.removeFromBottom (row);
    area.removeFromBottom (gap);
    sidechain.setBounds (area);
    sidechainLabel = under.removeFromLeft (60);
    listenSidechain.button.setBounds (under.removeFromLeft (64));
    under.removeFromLeft (gap);
    external.button.setBounds (under.removeFromLeft (72));

    // Timing and stereo
    auto options = timing.removeFromBottom (3 * row + 2 * gap);
    auto processingRow = options.removeFromTop (row);
    processing.setBounds (processingRow);
    options.removeFromTop (gap);
    auto oversamplingRow = options.removeFromTop (row);
    oversamplingLabel = oversamplingRow.removeFromLeft (84);
    oversampling.box.setBounds (oversamplingRow);
    options.removeFromTop (gap);
    displayLabel = options.removeFromLeft (84);
    displayMode.box.setBounds (options);

    timing.removeFromBottom (gap);
    auto switches = timing.removeFromBottom (row);
    auto left = switches.removeFromLeft (switches.getWidth() / 2);
    lookaheadOn.button.setBounds (left.withSizeKeepingCentre (48, 22));
    linkMode.box.setBounds (switches.withSizeKeepingCentre (84, 22));
    timing.removeFromBottom (4);
    lookahead.setBounds (timing.removeFromLeft (timing.getWidth() / 2));
    stereoLink.setBounds (timing);

    auto inputs = gains.removeFromTop (gains.getHeight() / 2);
    inputGain.setBounds (inputs.removeFromLeft (inputs.getWidth() / 2).reduced (0, 8));
    inputPan.setBounds (inputs.reduced (4, 14));
    outputGain.setBounds (gains.removeFromLeft (gains.getWidth() / 2).reduced (0, 8));
    outputPan.setBounds (gains.reduced (4, 14));
}
