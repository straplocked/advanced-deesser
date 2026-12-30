/*
 * Advanced De-Esser - Open-source de-esser plugin
 * Copyright (C) 2026 Advanced De-Esser contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Runs the shared conformance tests (pfs-core/test) on this plugin.
 */

#define PFS_TEST_IMPLEMENTATION 1
#include <pfs_test/pfs_test.h>
#include <pfs_test/Presets.h>
#include <pfs_test/TrackLink.h>
#include <pfs_test/Window.h>
#include <pfs_test/AllPlugins.h>
#include "PluginProcessor.h"
#include "parameters/ParameterIDs.h"

namespace
{
    using juce::AudioProcessor;
    using pfs::test::setParam;
    using namespace ParamIDs;

    pfs::test::Config makeConfig()
    {
        pfs::test::Config c;
        c.category = "AdvancedDeEsser";
        c.create = [] { return std::make_unique<AdvancedDeEsserProcessor>(); };
        c.layouts = { juce::AudioChannelSet::mono(), juce::AudioChannelSet::stereo() };

        // No range, nothing to take away
        auto neutral = [] (bool lookahead, int oversampling, bool split)
        {
            return [=] (AudioProcessor& p)
            {
                setParam (p, kRange, 0.0f);
                setParam (p, kLookaheadOn, lookahead ? 1.0f : 0.0f);
                setParam (p, kOversample, (float) oversampling);
                setParam (p, kProcessing, split ? 1.0f : 0.0f);
            };
        };
        c.neutral = { { "wide", neutral (true, 0, false) },
                      { "split, 2x", neutral (true, 1, true) },
                      { "split, 4x", neutral (true, 2, true) },
                      { "no latency", neutral (false, 0, false) },
                      { "no latency, split", neutral (false, 0, true) } };

        auto working = [] (bool lookahead, int oversampling, bool split, float link)
        {
            return [=] (AudioProcessor& p)
            {
                setParam (p, kDetection, 1.0f);
                setParam (p, kThreshold, -58.0f);
                setParam (p, kRange, 18.0f);
                setParam (p, kLowFrequency, 2000.0f);
                setParam (p, kLookaheadOn, lookahead ? 1.0f : 0.0f);
                setParam (p, kOversample, (float) oversampling);
                setParam (p, kProcessing, split ? 1.0f : 0.0f);
                setParam (p, kStereoLink, link);
            };
        };
        c.busy = { { "wide", working (true, 0, false, 100.0f) },
                   { "split, 4x, unlinked", working (true, 2, true, 0.0f) },
                   { "split, 2x, middle", working (true, 1, true, 200.0f) },
                   { "no latency, split, half middle", working (false, 0, true, 150.0f) },
                   { "single vocal, everything", [] (AudioProcessor& p)
                   {
                       setParam (p, kThreshold, -60.0f);
                       setParam (p, kRange, 24.0f);
                       setParam (p, kProcessing, 1.0f);
                   } } };

        c.sweepBase = working (true, 0, false, 100.0f);
        pfs::test::addFactoryPresets<AdvancedDeEsserProcessor> (c);
        return c;
    }
}

static pfs::test::ConformanceTests conformanceTests (makeConfig());
static pfs::test::TrackLinkTests<AdvancedDeEsserProcessor> trackLinkTests ("AdvancedDeEsser");
static pfs::test::PresetTests<AdvancedDeEsserProcessor> presetTests ("AdvancedDeEsser", "range");
static pfs::test::WindowTests<AdvancedDeEsserProcessor> windowTests ("AdvancedDeEsser");
static pfs::test::AllPluginsTests<AdvancedDeEsserProcessor> allPluginsTests ("AdvancedDeEsser");
