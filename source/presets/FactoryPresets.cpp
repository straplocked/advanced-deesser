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

#include "FactoryPresets.h"
#include "../parameters/ParameterIDs.h"

namespace
{

enum Detection { Vocal, Allround };     // order of getDetectionNames()
enum Processing { Wide, Split };        // order of getProcessingNames()
constexpr float kAll = -60.0f;          // Single Vocal: every "s", however quiet

struct Settings
{
    Detection detection = Vocal;
    Processing processing = Wide;
    float threshold = -36, range = 6;
    float low = 5000, high = 14000;
    float lookahead = 10;
    bool lookaheadOn = true;
    float link = 100;
    bool sides = false;                 // for a link above 100
};

} // namespace

std::vector<pfs::Preset> FactoryPresets::getAll()
{
    std::vector<pfs::Preset> presets;
    auto add = [&presets] (const char* name, const char* category, const char* hint, const Settings& s)
    {
        using namespace ParamIDs;
        presets.push_back ({ name, category, hint, true, {},
            { { kThreshold, s.threshold }, { kRange, s.range }, { kDetection, (float) s.detection }, { kProcessing, (float) s.processing },
              { kLowFrequency, s.low }, { kHighFrequency, s.high }, { kLookaheadOn, s.lookaheadOn ? 1.0f : 0.0f }, { kLookahead, s.lookahead },
              { kStereoLink, s.link }, { kLinkMode, s.sides ? 1.0f : 0.0f }, { kInputGain, 0.0f }, { kOutputGain, 0.0f } } });
    };

    //==========================================================================
    add ("Vocal Natural", "Vocals", "A good start for any voice. Set how much with the Range.",
         { .threshold = -42 });
    add ("Vocal Gentle", "Vocals", "Only takes the edge off.",
         { .threshold = -36, .range = 3.5f });
    add ("Vocal Firm", "Vocals", "For a bright microphone or a sharp voice.",
         { .threshold = -45, .range = 9 });
    add ("Vocal Every S Alike", "Vocals", "Lowest threshold: quiet and loud \"s\" sounds lose the same. The Range does it all.",
         { .threshold = kAll, .range = 5 });
    add ("Vocal Deep Voice", "Vocals", "The band starts lower, where a deep voice hisses.",
         { .threshold = -42, .low = 3800, .high = 11000 });
    add ("Vocal High Voice", "Vocals", "The band starts higher, above the brightness of the voice.",
         { .threshold = -42, .low = 6200, .high = 16000 });
    add ("Vocal Keep The Attack", "Vocals", "Short lookahead: the first moment of each \"s\" stays, so words stay clear.",
         { .threshold = -42, .range = 7, .lookahead = 3 });
    add ("Vocal Split Band", "Vocals", "Turns down only the highs. For heavy settings that must not duck the voice.",
         { .processing = Split, .threshold = -45, .range = 9 });
    add ("Vocal Sh And Ch", "Vocals", "Catches the lower \"sh\" and \"ch\" as well.",
         { .threshold = -42, .low = 2800, .high = 10000 });
    add ("Before The Reverb", "Vocals", "On the send, in front of a reverb or delay, so that it does not hiss.",
         { .processing = Split, .threshold = kAll, .range = 14, .low = 4500, .high = 18000 });
    add ("After Heavy Compression", "Vocals", "Compression pulls up every \"s\". This puts them back.",
         { .threshold = -45, .range = 10, .low = 4800 });
    add ("Backing Vocals Tight", "Vocals", "Strong, so that stacked voices do not all hiss at once.",
         { .processing = Split, .threshold = kAll, .range = 12 });
    add ("Rap Close Mic", "Vocals", "Fast and firm for dense words.",
         { .threshold = -40, .range = 8, .low = 4500, .lookahead = 6 });

    //==========================================================================
    add ("Podcast Voice", "Talk & Comedy", "Gentle and steady for talking.",
         { .threshold = -45, .range = 6, .low = 4500, .high = 13000 });
    add ("Comedy Bit", "Talk & Comedy", "Several people on open mics.",
         { .processing = Split, .threshold = -42, .range = 7, .low = 4500 });
    add ("Phone Or Laptop Voice", "Talk & Comedy", "For recordings that end early at the top.",
         { .threshold = -45, .range = 7, .low = 3500, .high = 8000 });
    add ("Whisper", "Talk & Comedy", "Whispering is nearly all \"s\": high band, short range.",
         { .processing = Split, .threshold = kAll, .range = 4, .low = 6500, .high = 16000 });

    //==========================================================================
    add ("Hi-Hat Bleed Tamer", "Drums", "On the snare or tom mic: holds back the hat between hits.",
         { .detection = Allround, .processing = Split, .threshold = -34, .range = 6, .low = 6000, .high = 18000, .lookahead = 5 });
    add ("Harsh Cymbals", "Drums", "For overheads: the crashes get softer, the rest stays.",
         { .detection = Allround, .processing = Split, .threshold = -32, .range = 6, .low = 5000, .high = 16000, .lookahead = 8, .link = 100 });
    add ("E-Drums Bright Hats", "Drums", "On the stereo track of an electronic kit.",
         { .detection = Allround, .processing = Split, .threshold = -30, .range = 5, .low = 7000, .high = 18000, .lookahead = 6 });

    //==========================================================================
    add ("Guitar Pick Noise", "Guitars", "Acoustic guitar: softens the click of the pick.",
         { .detection = Allround, .processing = Split, .threshold = -40, .range = 6, .low = 4500, .high = 14000, .lookahead = 5 });
    add ("Guitar String Squeaks", "Guitars", "Fingers sliding on wound strings.",
         { .detection = Allround, .processing = Split, .threshold = -42, .range = 9, .low = 2500, .high = 9000 });
    add ("Fizzy Distortion", "Guitars", "Takes the fizz off an amp sim while it plays loud.",
         { .detection = Allround, .processing = Split, .threshold = -38, .range = 7, .low = 5000, .high = 14000 });
    add ("Bass Fret Clack", "Guitars", "Fret noise and clacks on a bass.",
         { .detection = Allround, .processing = Split, .threshold = -44, .range = 10, .low = 2000, .high = 9000, .lookahead = 6 });

    //==========================================================================
    add ("Synth Resonance Guard", "Keys & Synths", "Catches filter sweeps that get piercing.",
         { .detection = Allround, .processing = Split, .threshold = -32, .range = 10, .low = 3000, .high = 16000 });
    add ("Bright Keys", "Keys & Synths", "Electric pianos and organs with too much edge.",
         { .detection = Allround, .processing = Split, .threshold = -40, .range = 5, .low = 3500, .high = 12000 });

    //==========================================================================
    add ("Vocal Bus", "Buses", "All voices together.",
         { .processing = Split, .threshold = -42, .range = 6, .low = 5500, .high = 16000 });
    add ("Lead In The Middle", "Buses", "On a finished mix: works only on the middle, where the singer is.",
         { .processing = Split, .threshold = -42, .range = 5, .low = 5500, .link = 200 });
    add ("Bright Sides", "Buses", "On a finished mix: only the sides, for wide cymbals and guitars.",
         { .detection = Allround, .processing = Split, .threshold = -38, .range = 5, .low = 6000, .high = 18000, .link = 200, .sides = true });

    //==========================================================================
    add ("Jam Harshness", "Jams", "On a rough jam mix: rounds off cymbals and shouts.",
         { .detection = Allround, .processing = Split, .threshold = -32, .range = 4, .low = 4000, .high = 16000 });

    //==========================================================================
    add ("Mastering Soft Top", "Mastering", "Barely there. Lower the threshold until the loudest moments lose 1 or 2 dB.",
         { .detection = Allround, .processing = Split, .threshold = -28, .range = 2.5f, .low = 7000, .high = 20000, .lookahead = 8 });
    add ("Mastering High Limiter", "Mastering", "A limiter for the highs only. Bring the brightness back with a shelf behind it.",
         { .detection = Allround, .processing = Split, .threshold = -30, .range = 12, .low = 6000, .high = 20000, .lookahead = 8 });

    //==========================================================================
    add ("Live Vocal No Delay", "Live", "No latency, for monitoring and for the PA.",
         { .threshold = -40, .range = 6, .lookaheadOn = false });
    add ("Live Vocal No Delay Split", "Live", "No latency, and only the highs move.",
         { .processing = Split, .threshold = -40, .range = 8, .lookaheadOn = false });

    return presets;
}
