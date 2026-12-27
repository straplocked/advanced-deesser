/*
 * Advanced De-Esser - Open-source de-esser plugin
 * Copyright (C) 2026 Advanced De-Esser contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 *
 * What the de-esser does to the sound.
 */

#include "PluginProcessor.h"
#include "SyntheticVoice.h"
#include "parameters/ParameterIDs.h"

namespace
{
using namespace ParamIDs;
using Buffer = juce::AudioBuffer<float>;
using Settings = std::vector<std::pair<const char*, float>>;

double toDb (double gain) { return 20.0 * std::log10 (std::max (gain, 1.0e-9)); }

struct Rig
{
    explicit Rig (const Settings& settings = {}, double sampleRate = 48000.0, bool withSidechain = false) : rate (sampleRate)
    {
        if (withSidechain)
        {
            auto layout = processor.getBusesLayout();
            layout.inputBuses.getReference (1) = juce::AudioChannelSet::stereo();
            processor.setBusesLayout (layout);
        }
        for (const auto& [id, value] : settings)
            set (id, value);
        processor.setRateAndBufferSizeDetails (rate, 256);
        processor.prepareToPlay (rate, 256);
    }

    void set (const char* id, float value)
    {
        auto* p = processor.getAPVTS().getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (value));
    }

    /** The output with the latency taken out. */
    Buffer run (const Buffer& input, const Buffer* sidechain = nullptr)
    {
        const int latency = processor.getLatencySamples(), length = input.getNumSamples();
        Buffer all (sidechain != nullptr ? 4 : 2, length + latency);
        all.clear();
        for (int ch = 0; ch < 2; ++ch)
        {
            all.copyFrom (ch, 0, input, ch, 0, length);
            if (sidechain != nullptr)
                all.copyFrom (2 + ch, 0, *sidechain, ch, 0, length);
        }
        juce::MidiBuffer midi;
        for (int at = 0; at < all.getNumSamples(); at += 256)
        {
            Buffer block (all.getArrayOfWritePointers(), all.getNumChannels(), at, std::min (256, all.getNumSamples() - at));
            processor.processBlock (block, midi);
        }
        Buffer output (2, length);
        for (int ch = 0; ch < 2; ++ch)
            output.copyFrom (ch, 0, all, ch, latency, length);
        return output;
    }

    AdvancedDeEsserProcessor processor;
    double rate;
};

Buffer voice (double rate, double seconds, float gain = 1.0f)
{
    Buffer b (2, (int) (seconds * rate));
    SyntheticVoice source (rate);
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const float x = gain * source.next();
        b.setSample (0, i, x);
        b.setSample (1, i, x);
    }
    return b;
}

void addSine (Buffer& b, int channel, double rate, double hz, float amplitude, double from = 0.0, double to = 1.0e9)
{
    for (int i = 0; i < b.getNumSamples(); ++i)
        if (const double t = i / rate; t >= from && t < to)
            b.addSample (channel, i, amplitude * (float) std::sin (juce::MathConstants<double>::twoPi * hz * t));
}

Buffer sines (double rate, double seconds, double hz, float amplitude)
{
    Buffer b (2, (int) (seconds * rate));
    b.clear();
    addSine (b, 0, rate, hz, amplitude);
    addSine (b, 1, rate, hz, amplitude);
    return b;
}

/** Level change between two times, in dB. */
double change (const Buffer& in, const Buffer& out, double rate, double from, double to, int channel = 0)
{
    const int start = (int) (from * rate), length = (int) ((to - from) * rate);
    return toDb (out.getRMSLevel (channel, start, length)) - toDb (in.getRMSLevel (channel, start, length));
}

/** Amplitude of one frequency between two times. */
double amplitudeAt (const Buffer& b, int channel, double rate, double hz, double from, double to)
{
    double re = 0.0, im = 0.0, sum = 0.0;
    const int start = (int) (from * rate), end = (int) (to * rate);
    for (int i = start; i < end; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * (i - start) / (end - start));
        const double p = juce::MathConstants<double>::twoPi * hz * i / rate;
        re += w * b.getSample (channel, i) * std::cos (p);
        im += w * b.getSample (channel, i) * std::sin (p);
        sum += w;
    }
    return 2.0 * std::sqrt (re * re + im * im) / sum;
}

float largestDifference (const Buffer& a, const Buffer& b)
{
    float worst = 0.0f;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < a.getNumSamples(); ++i)
            worst = std::max (worst, std::abs (a.getSample (ch, i) - b.getSample (ch, i)));
    return worst;
}
} // namespace

class DeEsserTests : public juce::UnitTest
{
public:
    DeEsserTests() : juce::UnitTest ("De-essing", "AdvancedDeEsser") {}

    void runTest() override
    {
        testVoice();
        testTransparency();
        testAllround();
        testBands();
        testLookahead();
        testStereo();
        testListening();
        testSidechain();
        testLatency();
    }

private:
    void testVoice()
    {
        beginTest ("Single Vocal: turns down the s, not the vowel, at every sample rate");
        for (double rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            const auto in = voice (rate, 3.0);
            const auto out = Rig ({ { kRange, 9.0f } }, rate).run (in);
            for (int word = 0; word < 6; ++word)
            {
                const double start = word * SyntheticVoice::kWord;
                const auto where = " in word " + juce::String (word) + " at " + juce::String (rate);
                expectWithinAbsoluteError (change (in, out, rate, start + 0.02, start + 0.1), -9.0, 0.7, "s" + where);
                expectWithinAbsoluteError (change (in, out, rate, start + 0.2, start + 0.4), 0.0, 0.1, "vowel" + where);
            }
        }

        beginTest ("Single Vocal, lowest threshold: quiet and loud s sounds lose the same");
        for (float gain : { 1.0f, 0.1f, 0.03f })
        {
            const auto in = voice (48000.0, 2.0, gain);
            const auto out = Rig ({ { kThreshold, -60.0f }, { kRange, 6.0f } }).run (in);
            expectWithinAbsoluteError (change (in, out, 48000.0, 1.02, 1.1), -6.0, 0.5, "gain " + juce::String (gain));
            expectWithinAbsoluteError (change (in, out, 48000.0, 1.2, 1.4), 0.0, 0.1, "vowel, gain " + juce::String (gain));
        }

        beginTest ("Single Vocal: an s below the threshold stays");
        const auto quiet = voice (48000.0, 2.0, 0.03f);
        expectWithinAbsoluteError (change (quiet, Rig ({ { kThreshold, -20.0f } }).run (quiet), 48000.0, 1.02, 1.1), 0.0, 0.05);
    }

    void testTransparency()
    {
        beginTest ("Untouched: without anything to turn down the output is the input, bit for bit");
        auto in = sines (48000.0, 0.5, 300.0, 0.5f);
        addSine (in, 1, 48000.0, 1100.0, 0.2f);
        for (float lookahead : { 0.0f, 1.0f })
            for (float processing : { 0.0f, 1.0f })
                for (float oversampling : { 0.0f, 2.0f })
                {
                    if (lookahead == 0.0f && processing == 1.0f)
                        continue;       // a shelf at 0 dB rounds in the last digit
                    const auto out = Rig ({ { kLookaheadOn, lookahead }, { kProcessing, processing }, { kOversample, oversampling } }).run (in);
                    expectEquals (largestDifference (in, out), 0.0f);
                }

        // What 0 dB and a centred pan come out as on Apple silicon
        expectEquals (DeEsserParameterReader::exactZero (-8.05e-7f, 0.01f), 0.0f);
        expectEquals (DeEsserParameterReader::exactZero (1.49e-6f, 0.1f), 0.0f);
        expectEquals (DeEsserParameterReader::exactZero (-0.01f, 0.01f), -0.01f);
    }

    void testAllround()
    {
        beginTest ("Allround: the reduction grows with the level and stops at the Range");
        double last = 0.1;
        for (float level : { -40.0f, -29.0f, -26.0f, -20.0f, 0.0f })
        {
            const auto in = sines (48000.0, 0.6, 8000.0, juce::Decibels::decibelsToGain (level));
            const auto out = Rig ({ { kDetection, 1.0f }, { kThreshold, -30.0f }, { kRange, 12.0f } }).run (in);
            const double now = change (in, out, 48000.0, 0.3, 0.55);
            expect (now < last - (level > -30.0f ? 0.5 : 0.0) && now > -12.2, juce::String (level) + " dBFS: " + juce::String (now, 2) + " dB");
            if (level <= -40.0f)
                expectWithinAbsoluteError (now, 0.0, 0.01);
            last = now;
        }
        expectWithinAbsoluteError (last, -12.0, 0.2);

        beginTest ("The band: a tone outside of it does not trigger");
        for (double hz : { 2000.0, 15000.0 })
        {
            const auto in = sines (48000.0, 0.6, hz, 0.1f);
            const auto out = Rig ({ { kDetection, 1.0f }, { kThreshold, -36.0f }, { kLowFrequency, 5000.0f }, { kHighFrequency, 7000.0f } }).run (in);
            expectWithinAbsoluteError (change (in, out, 48000.0, 0.3, 0.55), 0.0, 0.3, juce::String (hz));
        }
    }

    void testBands()
    {
        beginTest ("Split Band turns down only the highs, Wide Band everything");
        auto in = sines (48000.0, 1.0, 10000.0, 0.2f);
        addSine (in, 0, 48000.0, 500.0, 0.2f);
        addSine (in, 1, 48000.0, 500.0, 0.2f);
        for (float lookahead : { 0.0f, 1.0f })
            for (float processing : { 0.0f, 1.0f })
                for (float oversampling : { 0.0f, 2.0f })
                {
                    const auto out = Rig ({ { kDetection, 1.0f }, { kThreshold, -60.0f }, { kRange, 10.0f }, { kLookaheadOn, lookahead },
                                            { kProcessing, processing }, { kOversample, oversampling } }).run (in);
                    const auto where = juce::String ("lookahead ") + juce::String (lookahead) + ", split " + juce::String (processing) + ", os " + juce::String (oversampling);
                    // The zero-latency shelf is gentler: 10 kHz is one octave above its corner
                    const double tolerance = lookahead == 0.0f && processing == 1.0f ? 3.0 : 0.15;
                    expectWithinAbsoluteError (toDb (amplitudeAt (out, 0, 48000.0, 10000.0, 0.4, 0.9) / 0.2), -10.0, tolerance, "10 kHz, " + where);
                    expectWithinAbsoluteError (toDb (amplitudeAt (out, 0, 48000.0, 500.0, 0.4, 0.9) / 0.2), processing == 1.0f ? 0.0 : -10.0, 0.15, "500 Hz, " + where);
                }
    }

    void testLookahead()
    {
        beginTest ("Lookahead: the reduction is there before the sound that causes it");
        // A steady low tone shows the gain, a burst at 0.5 s triggers
        auto in = sines (48000.0, 1.0, 1000.0, 0.1f);
        for (int ch = 0; ch < 2; ++ch)
            addSine (in, ch, 48000.0, 9000.0, 0.3f, 0.5, 0.7);
        auto gainBefore = [&] (float lookahead)
        {
            const auto out = Rig ({ { kDetection, 1.0f }, { kThreshold, -50.0f }, { kRange, 12.0f }, { kLookahead, lookahead } }).run (in);
            return change (in, out, 48000.0, 0.497, 0.5);
        };
        expectWithinAbsoluteError (gainBefore (0.0f), 0.0, 0.01);
        expect (gainBefore (5.0f) < -3.0, "5 ms: " + juce::String (gainBefore (5.0f)));
        expect (gainBefore (12.0f) < -9.0, "12 ms: " + juce::String (gainBefore (12.0f)));
    }

    void testStereo()
    {
        beginTest ("Stereo Link: 0 % keeps the sides apart, 100 % turns both down alike");
        auto in = sines (48000.0, 1.0, 400.0, 0.1f);
        addSine (in, 0, 48000.0, 9000.0, 0.3f);
        for (float link : { 0.0f, 50.0f, 100.0f })
        {
            const auto out = Rig ({ { kDetection, 1.0f }, { kThreshold, -50.0f }, { kRange, 12.0f }, { kStereoLink, link } }).run (in);
            expectWithinAbsoluteError (change (in, out, 48000.0, 0.4, 0.9, 0), -12.0, 0.2);
            expectWithinAbsoluteError (change (in, out, 48000.0, 0.4, 0.9, 1), -0.12 * link, 0.2);
        }

        beginTest ("Stereo Link 200 %: only the middle or only the sides");
        // 9 kHz in the middle, 7 kHz on the sides
        Buffer ms (2, 48000);
        ms.clear();
        for (int ch = 0; ch < 2; ++ch)
        {
            addSine (ms, ch, 48000.0, 9000.0, 0.2f);
            addSine (ms, ch, 48000.0, 7000.0, ch == 0 ? 0.2f : -0.2f);
        }
        for (float lookahead : { 0.0f, 1.0f })
            for (float side : { 0.0f, 1.0f })
            {
                const auto out = Rig ({ { kDetection, 1.0f }, { kThreshold, -50.0f }, { kRange, 12.0f }, { kStereoLink, 200.0f },
                                        { kLinkMode, side }, { kLookaheadOn, lookahead } }).run (ms);
                expectWithinAbsoluteError (toDb (amplitudeAt (out, 0, 48000.0, 9000.0, 0.4, 0.9) / 0.2), side == 0.0f ? -12.0 : 0.0, 0.2);
                expectWithinAbsoluteError (toDb (amplitudeAt (out, 1, 48000.0, 7000.0, 0.4, 0.9) / 0.2), side == 0.0f ? 0.0 : -12.0, 0.2);
            }
    }

    void testListening()
    {
        beginTest ("Delta: what is taken away and what is left add up to the input");
        const auto in = voice (48000.0, 2.0);
        for (float processing : { 0.0f, 1.0f })
        {
            auto sum = Rig ({ { kProcessing, processing } }).run (in);
            const auto delta = Rig ({ { kProcessing, processing }, { kDelta, 1.0f } }).run (in);
            for (int ch = 0; ch < 2; ++ch)
                sum.addFrom (ch, 0, delta, ch, 0, sum.getNumSamples());
            expect (largestDifference (in, sum) < 1.0e-5f);
        }

        beginTest ("Listen to what triggers: the s is there, the vowel is not");
        const auto trigger = Rig ({ { kListenTrigger, 1.0f } }).run (in);
        expect (change (in, trigger, 48000.0, 1.02, 1.1) > -8.0);     // the band filter takes the top
        expect (change (in, trigger, 48000.0, 1.2, 1.4) < -60.0);
    }

    void testSidechain()
    {
        beginTest ("External sidechain: another track triggers");
        const auto in = sines (48000.0, 1.0, 400.0, 0.2f), key = sines (48000.0, 1.0, 8000.0, 0.3f);
        const Settings settings { { kDetection, 1.0f }, { kThreshold, -50.0f }, { kRange, 10.0f } };
        auto on = settings;
        on.push_back ({ kSCExternal, 1.0f });
        expectWithinAbsoluteError (change (in, Rig (on, 48000.0, true).run (in, &key), 48000.0, 0.4, 0.9), -10.0, 0.2);
        expectWithinAbsoluteError (change (in, Rig (settings, 48000.0, true).run (in, &key), 48000.0, 0.4, 0.9), 0.0, 0.01);
    }

    void testLatency()
    {
        beginTest ("Latency: none with lookahead off, otherwise the same in every mode");
        const int latency = Rig().processor.getLatencySamples();
        expect (latency > (int) (0.015 * 48000.0) && latency < (int) (0.020 * 48000.0), juce::String (latency));
        for (float processing : { 0.0f, 1.0f })
            for (float oversampling : { 0.0f, 1.0f, 2.0f })
            {
                expectEquals (Rig ({ { kProcessing, processing }, { kOversample, oversampling }, { kLookahead, 3.0f } }).processor.getLatencySamples(), latency);
                expectEquals (Rig ({ { kProcessing, processing }, { kOversample, oversampling }, { kLookaheadOn, 0.0f } }).processor.getLatencySamples(), 0);
            }
    }
};

static DeEsserTests deEsserTests;
