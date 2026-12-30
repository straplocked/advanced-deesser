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
#include <unordered_map>

namespace HelpText
{

inline juce::String getHelpText (const juce::String& componentID)
{
    static const std::unordered_map<std::string, const char*> database = {
        // ==================== Header ====================
        { "header.prevPreset",   "Previous Preset \xe2\x80\x94 cycles backward through the preset list." },
        { "header.nextPreset",   "Next Preset \xe2\x80\x94 cycles forward through the preset list." },
        { "header.presetName",   "Current Preset \xe2\x80\x94 click to browse and select factory or user presets." },
        { "header.savePreset",   "Presets \xe2\x80\x94 save, rename, import and export presets, copy and paste settings, choose what new instances start with, or keep the gains when loading presets. You can also drop preset files on the window." },
        { "header.bypass",       "Bypass \xe2\x80\x94 passes the input through unchanged, delayed by the plugin's latency so that nothing shifts." },
        { "header.view",         "View \xe2\x80\x94 mini view, window sizes, and bigger text and controls." },
        { "header.all", "All plugins \xe2\x80\x94 the Advanced plugins of every track in one window. Change, bypass and copy any of them from here." },
        { "all.track", "Track \xe2\x80\x94 click to keep it at the top." },
        { "all.card", "Plugin \xe2\x80\x94 drag or click a value to change it, double-click for its default. Click the name to select it, with Shift or Cmd for several: the same control then moves on all of them. Double-click the name for a large view. The arrow has presets, copy, paste and undo." },
        { "all.filter", "Filter \xe2\x80\x94 only shows the tracks with this in their name." },
        { "all.kind", "Type \xe2\x80\x94 only shows one kind of plugin." },
        { "all.size", "Size \xe2\x80\x94 larger cards with more controls, or more of them at once. Pinching does the same." },
        { "all.close", "Close \xe2\x80\x94 back to this plugin. Esc does the same." },
        { "header.undo",         "Undo \xe2\x80\x94 reverses the last parameter change (Cmd+Z)." },
        { "header.redo",         "Redo \xe2\x80\x94 re-applies the last undone change (Cmd+Shift+Z)." },
        { "header.abToggle",     "A/B Compare \xe2\x80\x94 toggles between two independent settings for quick comparison." },
        { "header.copyAB",       "Copy A to B (or B to A) \xe2\x80\x94 copies the active state to the inactive slot." },
        { "header.delta",        "Delta Listen \xe2\x80\x94 plays only what is being taken away." },
        { "header.midiLearn",    "MIDI Learn \xe2\x80\x94 assigns MIDI CC messages to controls for hardware control." },

        // ==================== Controls ====================
        { "controls.threshold", "Threshold \xe2\x80\x94 " "how loud the band has to be before anything happens. The ring shows its level now. In Single Vocal at the far left (-\xe2\x88\x9e" ") every \"s\" is turned down, however quiet: the Range alone decides how much." },
        { "controls.range", "Range \xe2\x80\x94 " "the most that is taken away, in dB. 4 to 8 dB sounds natural on most voices." },
        { "controls.detection", "Detection \xe2\x80\x94 " "Single Vocal tells \"s\" sounds from the rest of a voice. Allround looks only at the level in the band: for whole mixes, drums, guitars and anything else harsh." },
        { "controls.processing", "Processing \xe2\x80\x94 " "Wide Band turns the whole sound down for the length of the \"s\", most natural on a single voice. Split Band turns down only what lies above the low edge of the band, best for mixes." },
        { "controls.listenTrigger", "Listen to What Triggers \xe2\x80\x94 " "plays only what is recognised. You should hear \"s\" sounds and nothing else." },
        { "controls.lookahead", "Lookahead \xe2\x80\x94 " "how early the reduction starts before an \"s\" (0 to 15 ms). About 10 ms catches all of it, less keeps its first moment." },
        { "controls.lookaheadOn", "Lookahead On \xe2\x80\x94 " "off: no delay at all, for singing through the plugin while recording. Works in both processing modes; oversampling then rests." },
        { "controls.stereoLink", "Stereo Link \xe2\x80\x94 " "0%: left and right on their own. 100%: both turned down alike, so the picture stays put. Beyond that, towards only the middle or only the sides." },
        { "controls.linkMode", "Mid or Side \xe2\x80\x94 " "what Stereo Link beyond 100% works on: only the middle (a lead vocal in a mix) or only the sides." },
        { "controls.oversampling", "Oversampling \xe2\x80\x94 " "makes fast reductions cleaner, for more CPU. It does not change the delay." },
        { "controls.displayMode", "Display Mode \xe2\x80\x94 " "Fast (9 seconds), Slow (36 seconds), Slow Down (fast on the right, two minutes ago on the left), Infinite (everything since the window opened), or Off." },
        { "controls.inputGain", "Input Gain \xe2\x80\x94 " "level into the plugin. Alt-drag moves the output the other way." },
        { "controls.inputPan", "Input Pan \xe2\x80\x94 " "balance between left and right before de-essing." },
        { "controls.outputGain", "Output Gain \xe2\x80\x94 " "level after de-essing. Alt-drag moves the input the other way." },
        { "controls.outputPan", "Output Pan \xe2\x80\x94 " "balance between left and right after de-essing." },
        { "sidechain.display", "Trigger Band \xe2\x80\x94 " "only what lies between the edges triggers. Drag an edge, or the middle to move both; Shift for fine steps, double-click for the default. It lights up while something is turned down." },
        { "sidechain.listen", "Listen \xe2\x80\x94 " "plays the band that triggers, to find where the \"s\" sounds sit." },
        { "sidechain.external", "External Sidechain \xe2\x80\x94 " "another track triggers instead of this one. Choose it in the host, for example the dry vocal to de-ess its reverb." },
        { "meters.levels", "Levels \xe2\x80\x94 " "input, output and gain reduction. Click to start the highest values again." },
    };

    auto it = database.find (componentID.toStdString());
    if (it != database.end())
        return juce::String::fromUTF8 (it->second);

    return {};
}

} // namespace HelpText
