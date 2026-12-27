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

namespace Constants
{
    // Window
    constexpr int kDefaultEditorWidth = 1056;
    constexpr int kDefaultEditorHeight = 680;
    constexpr int kUITimerHz = 30;
    constexpr int kHeaderHeight = 40;
    constexpr int kControlPanelHeight = 262;
    constexpr int kMeterWidth = 92;

    // Parameter ranges
    constexpr float kMinThreshold = -60.0f;
    constexpr float kDefaultThreshold = -36.0f;
    constexpr float kMaxRange = 24.0f;
    constexpr float kDefaultRange = 6.0f;
    constexpr float kMinFrequency = 2000.0f;
    constexpr float kMaxFrequency = 20000.0f;
    constexpr float kDefaultLowFrequency = 5000.0f;
    constexpr float kDefaultHighFrequency = 14000.0f;
    constexpr float kMaxLookaheadMs = 15.0f;
    constexpr float kDefaultLookahead = 10.0f;
    constexpr float kMaxGain = 36.0f;

    // Meters
    constexpr float kMeterMinDB = -60.0f;
    constexpr float kPeakHoldTimeMs = 1500.0f;
    constexpr float kPeakDecayDBPerSec = 20.0f;
}
