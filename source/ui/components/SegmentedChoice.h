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
#include "../LookAndFeel/ColourPalette.h"
#include <memory>
#include <vector>

// A choice parameter with all its options side by side.
class SegmentedChoice : public juce::Component
{
public:
    SegmentedChoice (juce::AudioProcessorValueTreeState& apvts, const char* parameterID, const juce::StringArray& names, const juce::String& helpID)
        : attachment (*apvts.getParameter (parameterID), [this] (float v) { show (juce::roundToInt (v)); })
    {
        for (int i = 0; i < names.size(); ++i)
        {
            auto& button = *buttons.emplace_back (std::make_unique<juce::TextButton> (names[i]));
            button.setComponentID (helpID);
            button.setColour (juce::TextButton::buttonOnColourId, ColourPalette::gainReduction().withAlpha (0.3f));
            button.setColour (juce::TextButton::textColourOffId, ColourPalette::textDim());
            button.setColour (juce::TextButton::textColourOnId, ColourPalette::textBright());
            button.onClick = [this, i] { attachment.setValueAsCompleteGesture ((float) i); };
            addAndMakeVisible (button);
        }
        attachment.sendInitialUpdate();
    }

    void resized() override
    {
        auto area = getLocalBounds();
        for (size_t i = 0; i < buttons.size(); ++i)
            buttons[i]->setBounds (area.removeFromLeft (area.getWidth() / (int) (buttons.size() - i)));
    }

private:
    void show (int index)
    {
        for (int i = 0; i < (int) buttons.size(); ++i)
            buttons[(size_t) i]->setToggleState (i == index, juce::dontSendNotification);
    }

    std::vector<std::unique_ptr<juce::TextButton>> buttons;
    juce::ParameterAttachment attachment;
};
