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
    : ScaledEditor (p),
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

    content.addAndMakeVisible (headerToolbar);
    content.addAndMakeVisible (levelDisplay);
    content.addAndMakeVisible (levelMeter);
    content.addChildComponent (compactMeters);
    content.addAndMakeVisible (controlPanel);
    content.addChildComponent (presetBrowser);      // hidden initially
    content.addAndMakeVisible (helpOverlay);        // always on top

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
    setContentSize (saved.x > 0 ? juce::jlimit (kMinWidth, kMaxWidth, saved.x) : Constants::kDefaultEditorWidth, fullHeight);
    compactAttachment.sendInitialUpdate();
    addAllPlugins (p.getTrackLink(), ColourPalette::clashColours(), headerToolbar.getAllButton(), headerToolbar, helpOverlay);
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

void AdvancedDeEsserEditor::paintContent (juce::Graphics& g)
{
    g.fillAll (ColourPalette::background());
}

void AdvancedDeEsserEditor::updateSizeLimits()
{
    if (compact)
        setContentLimits (kMinWidth, kCompactHeight, kMaxWidth, kCompactHeight);
    else
        setContentLimits (kMinWidth, kMinHeight, kMaxWidth, kMaxHeight);
}

void AdvancedDeEsserEditor::setCompact (bool shouldBeCompact)
{
    if (compact == shouldBeCompact)
        return;
    if (shouldBeCompact)
        fullHeight = getChosenSize().y;
    compact = shouldBeCompact;

    for (juce::Component* c : std::initializer_list<juce::Component*> { &levelDisplay, &levelMeter })
        c->setVisible (! compact);
    compactMeters.setVisible (compact);
    presetBrowser.setVisible (false);

    updateSizeLimits();
    setContentSize (getChosenSize().x, compact ? kCompactHeight : fullHeight);
    layoutContent();
}

void AdvancedDeEsserEditor::sizePicked (int width, int height)
{
    if (compact)
        compactAttachment.setValueAsCompleteGesture (0.0f);
    setContentSize (width, height);
}

void AdvancedDeEsserEditor::showViewMenu (juce::Component& button)
{
    juce::PopupMenu menu;
    menu.setLookAndFeel (&getLookAndFeel());
    menu.addItem ("Mini view", true, compact, [this] { compactAttachment.setValueAsCompleteGesture (compact ? 0.0f : 1.0f); });
    addViewItems (menu, { { "Small", kMinWidth, 560 },
                          { "Medium", Constants::kDefaultEditorWidth, Constants::kDefaultEditorHeight },
                          { "Large", 1400, 860 } });
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&button).withDeletionCheck (*this));
}

bool AdvancedDeEsserEditor::keyPressed (const juce::KeyPress& key)
{
    const auto mods = key.getModifiers();
    if (mods.isCommandDown() && (key.getKeyCode() == 'Z' || key.getKeyCode() == 'z'))
        return mods.isShiftDown() ? processorRef.getUndoManager().redo() : processorRef.getUndoManager().undo();
    return false;
}

void AdvancedDeEsserEditor::layoutContent()
{
    auto bounds = content.getLocalBounds();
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
    processorRef.setEditorSize (getChosenSize().x, compact ? fullHeight : getChosenSize().y);

    helpOverlay.setBounds (content.getLocalBounds());
    helpOverlay.toFront (false);
}
