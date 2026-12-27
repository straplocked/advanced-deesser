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

#include <juce_core/juce_core.h>

namespace ParamIDs
{
    constexpr const char* kThreshold       = "threshold";
    constexpr const char* kRange           = "range";
    constexpr const char* kDetection       = "detection";
    constexpr const char* kProcessing      = "processing";
    constexpr const char* kLowFrequency    = "low_freq";
    constexpr const char* kHighFrequency   = "high_freq";
    constexpr const char* kLookaheadOn     = "lookahead_on";
    constexpr const char* kLookahead       = "lookahead";
    constexpr const char* kStereoLink      = "stereo_link";
    constexpr const char* kLinkMode        = "link_mode";
    constexpr const char* kOversample      = "oversample";
    constexpr const char* kSCExternal      = "sc_external";
    constexpr const char* kListenSidechain = "listen_sidechain";
    constexpr const char* kListenTrigger   = "listen_trigger";
    constexpr const char* kDelta           = "delta";
    constexpr const char* kInputGain       = "input_gain";
    constexpr const char* kInputPan        = "input_pan";
    constexpr const char* kOutputGain      = "output_gain";
    constexpr const char* kOutputPan       = "output_pan";
    constexpr const char* kDisplayMode     = "display_mode";
    constexpr const char* kBypass          = "bypass";
    constexpr const char* kCompactMode     = "compact_mode";

    // The orders are saved with sessions: only append.
    inline juce::StringArray getDetectionNames()    { return { "Single Vocal", "Allround" }; }
    inline juce::StringArray getProcessingNames()   { return { "Wide Band", "Split Band" }; }
    inline juce::StringArray getLinkModeNames()     { return { "Mid Only", "Side Only" }; }
    inline juce::StringArray getOversamplingNames() { return { "1x", "2x", "4x" }; }
    inline juce::StringArray getDisplayModeNames()  { return { "Slow Down", "Fast", "Slow", "Infinite", "Off" }; }
}
