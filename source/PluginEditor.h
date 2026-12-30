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

#include "PluginProcessor.h"
#include "ui/components/CompactMeters.h"
#include "ui/components/LevelDisplay.h"
#include "ui/components/LevelMeterComponent.h"
#include "ui/components/ControlPanel.h"
#include "ui/components/HeaderToolbar.h"
#include "ui/components/PresetBrowserPanel.h"
#include "ui/help/HelpOverlay.h"
#include "ui/LookAndFeel/AdvancedDeEsserLookAndFeel.h"
#include <juce_gui_extra/juce_gui_extra.h>

class AdvancedDeEsserEditor : public pfs::ScaledEditor,
                              public pfs::PresetDropTarget,
                              public juce::Timer
{
public:
    explicit AdvancedDeEsserEditor (AdvancedDeEsserProcessor&);
    ~AdvancedDeEsserEditor() override;

    void timerCallback() override;
    bool keyPressed (const juce::KeyPress& key) override;

    // Mini view: the controls and two wide meters
    void setCompact (bool shouldBeCompact);
    bool isCompact() const { return compact; }

private:
    void paintContent (juce::Graphics&) override;
    void layoutContent() override;
    void sizePicked (int width, int height) override;
    void showViewMenu (juce::Component& button);
    void updateSizeLimits();

    AdvancedDeEsserProcessor& processorRef;
    AdvancedDeEsserLookAndFeel lookAndFeel;

    HeaderToolbar headerToolbar;
    LevelDisplay levelDisplay;
    LevelMeterComponent levelMeter;
    CompactMeters compactMeters;
    ControlPanel controlPanel;
    PresetBrowserPanel presetBrowser;
    HelpOverlay helpOverlay;

    MeterFrame frame;
    bool compact = false;
    int fullHeight = 0;             // to go back to from the mini view
    juce::ParameterAttachment compactAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AdvancedDeEsserEditor)
};
