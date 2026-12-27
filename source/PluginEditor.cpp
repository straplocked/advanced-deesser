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

#include "PluginEditor.h"
#include "utils/Constants.h"
#include "ui/LookAndFeel/ColourPalette.h"
#include "parameters/ParameterIDs.h"

namespace
{
    constexpr int kMinWidth = 960, kMinHeight = 480, kMaxWidth = 3840, kMaxHeight = 2160;
    constexpr int kCompactHeight = Constants::kHeaderHeight + CompactMeters::kHeight + Constants::kControlPanelHeight;
}

AdvancedDeEsserEditor::AdvancedDeEsserEditor (AdvancedDeEsserProcessor& p)
    : AudioProcessorEditor (&p),
      processorRef (p),
      headerToolbar (p),
      levelDisplay (p.getMeterData()),
      controlPanel (p.getAPVTS(), p.getMIDILearnManager(), p.getMeterData()),
      presetBrowser (p.getPresetManager()),
      compactAttachment (*p.getAPVTS().getParameter (ParamIDs::kCompactMode), [this] (float value) { setCompact (value >= 0.5f); })
{
    // Read first: laying out writes the size back
    const auto saved = p.getEditorSize();
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (headerToolbar);
    addAndMakeVisible (levelDisplay);
    addAndMakeVisible (levelMeter);
    addChildComponent (compactMeters);
    addAndMakeVisible (controlPanel);
    addChildComponent (presetBrowser);      // hidden initially
    addAndMakeVisible (helpOverlay);        // always on top

    headerToolbar.onPresetNameClicked = [this]
    {
        if (compact)
            compactAttachment.setValueAsCompleteGesture (0.0f);     // the browser needs the room
        presetBrowser.setVisible (! presetBrowser.isVisible());
    };
    onPresetFiles = [this] (const juce::StringArray& files)
    {
        if (! presetBrowser.isVisible())
            headerToolbar.onPresetNameClicked();
        presetBrowser.importFiles (files);
    };
    headerToolbar.onViewClicked = [this] (juce::Component& button) { showViewMenu (button); };

    levelMeter.onPeakReset = [&p] { p.getMeterData().resetPeaks(); };
    levelDisplay.onMeterFrame = [this] (const MeterFrame& newFrame)
    {
        frame = newFrame;
        levelMeter.setFrame (frame);
        compactMeters.setFrame (frame);
    };

    timerCallback();
    startTimerHz (Constants::kUITimerHz);

    setWantsKeyboardFocus (true);
    setResizable (true, true);
    updateSizeLimits();
    fullHeight = saved.y > 0 ? juce::jlimit (kMinHeight, kMaxHeight, saved.y) : Constants::kDefaultEditorHeight;
    setSize (saved.x > 0 ? juce::jlimit (kMinWidth, kMaxWidth, saved.x) : Constants::kDefaultEditorWidth, fullHeight);
    compactAttachment.sendInitialUpdate();
}

AdvancedDeEsserEditor::~AdvancedDeEsserEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

// Parameters may change on the audio thread, so the display asks for its mode
void AdvancedDeEsserEditor::timerCallback()
{
    levelDisplay.setDisplayMode (juce::roundToInt (processorRef.getAPVTS().getRawParameterValue (ParamIDs::kDisplayMode)->load()));
    controlPanel.update (frame);
}

void AdvancedDeEsserEditor::paint (juce::Graphics& g)
{
    g.fillAll (ColourPalette::background());
}

void AdvancedDeEsserEditor::updateSizeLimits()
{
    if (compact)
        setResizeLimits (kMinWidth, kCompactHeight, kMaxWidth, kCompactHeight);
    else
        setResizeLimits (kMinWidth, kMinHeight, kMaxWidth, kMaxHeight);
}

void AdvancedDeEsserEditor::setCompact (bool shouldBeCompact)
{
    if (compact == shouldBeCompact)
        return;
    if (shouldBeCompact)
        fullHeight = getHeight();
    compact = shouldBeCompact;

    for (juce::Component* c : std::initializer_list<juce::Component*> { &levelDisplay, &levelMeter })
        c->setVisible (! compact);
    compactMeters.setVisible (compact);
    presetBrowser.setVisible (false);

    updateSizeLimits();
    setSize (getWidth(), compact ? kCompactHeight : fullHeight);
    resized();
}

void AdvancedDeEsserEditor::setFullSize (int width, int height)
{
    if (compact)
        compactAttachment.setValueAsCompleteGesture (0.0f);
    setSize (juce::jlimit (kMinWidth, kMaxWidth, width), juce::jlimit (kMinHeight, kMaxHeight, height));
}

void AdvancedDeEsserEditor::showViewMenu (juce::Component& button)
{
    juce::PopupMenu menu;
    menu.addItem (1, "Mini view", true, compact);
    menu.addSeparator();
    menu.addItem (2, "Small");
    menu.addItem (3, "Medium");
    menu.addItem (4, "Large");
    menu.addItem (5, "Fill the screen");

    juce::Component::SafePointer<AdvancedDeEsserEditor> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&button), [safe] (int result)
    {
        if (safe == nullptr)
            return;
        if (result == 1)      safe->compactAttachment.setValueAsCompleteGesture (safe->compact ? 0.0f : 1.0f);
        else if (result == 2) safe->setFullSize (kMinWidth, 560);
        else if (result == 3) safe->setFullSize (Constants::kDefaultEditorWidth, Constants::kDefaultEditorHeight);
        else if (result == 4) safe->setFullSize (1400, 860);
        else if (result == 5)
        {
            // The host draws its own title bar around the window: leave room for it
            if (auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect (safe->getScreenBounds()))
                safe->setFullSize (display->userBounds.getWidth(), display->userBounds.getHeight() - 60);
        }
    });
}

bool AdvancedDeEsserEditor::keyPressed (const juce::KeyPress& key)
{
    const auto mods = key.getModifiers();
    if (mods.isCommandDown() && (key.getKeyCode() == 'Z' || key.getKeyCode() == 'z'))
        return mods.isShiftDown() ? processorRef.getUndoManager().redo() : processorRef.getUndoManager().undo();
    return false;
}

void AdvancedDeEsserEditor::resized()
{
    auto bounds = getLocalBounds();
    headerToolbar.setBounds (bounds.removeFromTop (Constants::kHeaderHeight));
    controlPanel.setBounds (bounds.removeFromBottom (Constants::kControlPanelHeight));

    if (compact)
    {
        compactMeters.setBounds (bounds);
    }
    else
    {
        levelMeter.setBounds (bounds.removeFromRight (Constants::kMeterWidth));
        levelDisplay.setBounds (bounds);
        presetBrowser.setBounds (bounds.withLeft (bounds.getRight() - 385));
    }
    processorRef.setEditorSize (getWidth(), compact ? fullHeight : getHeight());

    helpOverlay.setBounds (getLocalBounds());
    helpOverlay.toFront (false);
}
