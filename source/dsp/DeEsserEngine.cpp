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

#include "DeEsserEngine.h"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr float kLn10Over20 = 0.115129254649702f;

    float dbToGain (float dB) { return std::exp (kLn10Over20 * dB); }

    /** Balance: the centre leaves both sides alone. */
    float panGain (float pan, int channel)
    {
        const float p = 0.01f * pan;
        return std::min (1.0f, channel == 0 ? 1.0f - p : 1.0f + p);
    }
}

void DeEsserEngine::Ring::prepare (int maxDelay)
{
    int size = 1;
    while (size < maxDelay + 4)
        size <<= 1;
    mask = size - 1;
    data.assign ((size_t) size, 0.0f);
}

float DeEsserEngine::Ballistics::process (float depth, int holdSamples, float attack, float release) noexcept
{
    if (depth >= held)
    {
        held = depth;
        holdLeft = holdSamples;
    }
    else if (holdLeft > 0)
        --holdLeft;
    else
        held += release * (depth - held);

    value += attack * (held - value);
    if (value < 1.0e-6f)
        value = 0.0f;       // truly nothing, so that the audio passes untouched
    return value;
}

float DeEsserEngine::Fader::next (float step) noexcept
{
    if (state == Fade::out)
        gain = std::max (0.0f, gain - step);
    else if (state == Fade::in)
    {
        if (hold > 0)
            --hold;
        else if ((gain = std::min (1.0f, gain + step)) >= 1.0f)
            state = Fade::none;
    }
    return gain;
}

void DeEsserEngine::prepare (double sampleRate, int maxBlockSize, int numChannels)
{
    rate = sampleRate;
    maxBlock = std::max (1, maxBlockSize);
    channels = std::clamp (numChannels, 1, 2);

    for (auto& d : detectors)
    {
        d.setBand (parameters.lowFrequency, std::max (parameters.highFrequency, parameters.lowFrequency));
        d.prepare (rate);
    }
    splitter.prepare (rate, parameters.lowFrequency);
    oversampler.prepare (rate, maxBlock, channels);
    oversampler.setFactor (parameters.oversample);
    work.setSize (channels, maxBlock);
    matrices.resize ((size_t) maxBlock);
    depthOut.resize ((size_t) maxBlock);
    dryOut.resize ((size_t) maxBlock);
    listenOut.resize ((size_t) maxBlock);

    maxLookahead = (int) std::ceil (Constants::kMaxLookaheadMs * 0.001 * rate);
    fullLatency = maxLookahead + splitter.getLatencySamples() + oversampler.getMaxLatencySamples();
    for (auto* rings : { &rawInput, &input, &keyBand, &depthLine })
        for (auto& r : *rings)
            r.prepare (fullLatency + maxBlock + 2);

    for (auto* s : { &threshold, &range, &lookahead, &link, &side, &split, &inGain[0], &inGain[1], &outGain[0], &outGain[1] })
        s->prepare (20.0, rate);
    for (auto* s : { &lowFrequency, &highFrequency })
        s->prepare (15.0, rate);
    for (auto* s : { &external, &bypass, &delta, &listenKey, &listenTrigger })
        s->prepare (5.0, rate);
    fadeStep = (float) (1.0 / (0.005 * rate));

    meters.prepare (rate, channels);
    prepared = true;
    reset();
}

void DeEsserEngine::reset()
{
    if (! prepared)
        return;
    for (auto& d : detectors)
        d.reset();
    for (auto& b : ballistics)
        b.reset();
    splitter.reset();
    oversampler.reset();
    for (auto* rings : { &rawInput, &input, &keyBand, &depthLine })
        for (auto& r : *rings)
            r.clear();
    now = 0;
    lastMatrix = {};
    shelfState = {};
    outputFade = correctionFade = {};
    meters.reset();

    // Straight to where the controls are
    const auto& p = parameters;
    threshold.value = p.threshold;
    range.value = p.range;
    lowFrequency.value = p.lowFrequency;
    highFrequency.value = std::max (p.highFrequency, p.lowFrequency);
    lookahead.value = p.lookaheadMs;
    link.value = p.stereoLink;
    side.value = p.linkMode == DeEsserParameters::sideOnly ? 1.0f : 0.0f;
    split.value = p.processing == DeEsserParameters::splitBand ? 1.0f : 0.0f;
    for (int ch = 0; ch < 2; ++ch)
    {
        inGain[(size_t) ch].value = dbToGain (p.inputGain) * (channels > 1 ? panGain (p.inputPan, ch) : 1.0f);
        outGain[(size_t) ch].value = dbToGain (p.outputGain) * (channels > 1 ? panGain (p.outputPan, ch) : 1.0f);
    }
    external.value = p.scExternal ? 1.0f : 0.0f;
    bypass.value = p.bypass ? 1.0f : 0.0f;
    delta.value = p.delta ? 1.0f : 0.0f;
    listenKey.value = p.listenSidechain ? 1.0f : 0.0f;
    listenTrigger.value = p.listenTrigger ? 1.0f : 0.0f;
    shelfInMiddleSide = channels > 1 && link.value > 100.0f;

    lookaheadActive = p.lookaheadOn;
    oversampler.setFactor (p.oversample);
    updateDelays();
}

void DeEsserEngine::updateDelays()
{
    const int filter = oversampler.getLatencySamples();
    targetDelay = maxLookahead + oversampler.getMaxLatencySamples() - filter;
    // The gain is applied between the up and the down filter: half way
    gainDelay = (float) (splitter.getLatencySamples() + targetDelay) + 0.5f * (float) filter;
}

void DeEsserEngine::applyModeChange()
{
    if (outputFade.state == Fade::out && outputFade.gain <= 0.0f)
    {
        lookaheadActive = parameters.lookaheadOn;
        oversampler.reset();
        shelfState = {};
        lastMatrix = {};
        // The delay lines never stop, only the oversampling filters start empty
        outputFade.state = Fade::in;
        outputFade.hold = lookaheadActive ? 2 * oversampler.getMaxLatencySamples() : 0;
    }
    if (correctionFade.state == Fade::out && correctionFade.gain <= 0.0f)
    {
        oversampler.setFactor (parameters.oversample);
        updateDelays();
        correctionFade.state = Fade::in;
        correctionFade.hold = 2 * oversampler.getLatencySamples();
    }
}

DeEsserEngine::Matrix DeEsserEngine::makeMatrix (const Frame& depth, float rangeDb, float middleSide) const noexcept
{
    // Gain minus one: what to add to the signal
    auto change = [&] (float d) { return d <= 0.0f ? 0.0f : dbToGain (-rangeDb * d) - 1.0f; };
    if (middleSide <= 0.0f)
        return { { change (depth[0]), change (depth[1]) }, 0.0f };

    // Past 100 % both sides share one depth, and the middle or the side drops out
    const float s = side.value;
    const float middle = change (depth[0] * (1.0f - middleSide * s));
    const float sides = change (depth[0] * (1.0f - middleSide * (1.0f - s)));
    const float same = 0.5f * (middle + sides);
    return { { same, same }, 0.5f * (middle - sides) };
}

DeEsserEngine::Frame DeEsserEngine::shelfCorrection (const Frame& in, const Frame& depth, float rangeDb, float middleSide, float frequency) noexcept
{
    // The filters run on left/right or on middle/side. At the point where the
    // two meet all gains are equal, so the states can simply be converted.
    const bool useMiddleSide = middleSide > 0.0f;
    if (useMiddleSide != shelfInMiddleSide)
    {
        const float scale = useMiddleSide ? 0.5f : 1.0f;
        for (auto& s : shelfState)
            s = { scale * (s[0] + s[1]), scale * (s[0] - s[1]) };
        shelfInMiddleSide = useMiddleSide;
    }

    Frame x = in, d = depth;
    if (useMiddleSide)
    {
        x = { 0.5f * (in[0] + in[1]), 0.5f * (in[0] - in[1]) };
        d = { depth[0] * (1.0f - middleSide * side.value), depth[0] * (1.0f - middleSide * (1.0f - side.value)) };
    }

    const float g = std::tan (juce::MathConstants<float>::pi * std::min (frequency / (float) rate, 0.45f));
    const float k = g / (1.0f + g);
    Frame change {};
    for (size_t ch = 0; ch < 2; ++ch)
    {
        const float half = dbToGain (-0.5f * rangeDb * d[ch]);
        float y = x[ch];
        for (auto& state : shelfState)
        {
            const float v = k * (y - state[ch]);
            const float low = v + state[ch];
            state[ch] = low + v;
            y = low + half * (y - low);
        }
        change[ch] = y - x[ch];
    }
    if (useMiddleSide)
        return { change[0] + change[1], change[0] - change[1] };
    return change;
}

void DeEsserEngine::process (juce::AudioBuffer<float>& buffer, const juce::AudioBuffer<float>* sidechain)
{
    const int total = buffer.getNumSamples();
    if (! prepared || buffer.getNumChannels() < channels || total <= 0)
        return;

    if (sidechain != nullptr && (sidechain->getNumChannels() < 1 || sidechain->getNumSamples() < total))
        sidechain = nullptr;

    // Switches are looked at every kSwitchGrid samples, also within a block, so
    // that the buffer size makes no difference
    constexpr int kSwitchGrid = 64;
    for (int start = 0; start < total;)
    {
        if (now % kSwitchGrid == 0)
        {
            if (outputFade.state == Fade::none && parameters.lookaheadOn != lookaheadActive)
                outputFade.state = Fade::out;
            if (correctionFade.state == Fade::none && parameters.oversample != oversampler.getFactorIndex())
                correctionFade.state = Fade::out;
            applyModeChange();
        }
        const int untilGrid = kSwitchGrid - (int) (now % kSwitchGrid);
        const bool switching = outputFade.state != Fade::none || correctionFade.state != Fade::none
                            || parameters.lookaheadOn != lookaheadActive || parameters.oversample != oversampler.getFactorIndex();
        const int n = std::min ({ total - start, maxBlock, switching ? untilGrid : maxBlock });

        float* data[2] = { buffer.getWritePointer (0, start), buffer.getWritePointer (channels > 1 ? 1 : 0, start) };
        const float* key[2] = {};
        const int keyChannels = sidechain != nullptr ? std::min (2, sidechain->getNumChannels()) : 0;
        for (int ch = 0; ch < keyChannels; ++ch)
            key[ch] = sidechain->getReadPointer (ch, start);

        processChunk (data, key, keyChannels, n);
        start += n;
    }
    meters.publish();
}

void DeEsserEngine::processChunk (float* const* data, const float* const* sidechain, int numSidechainChannels, int numSamples)
{
    const auto& p = parameters;
    const bool stereo = channels > 1;
    const float keyHigh = std::max (p.highFrequency, p.lowFrequency);
    const float targetIn[2]  = { dbToGain (p.inputGain) * (stereo ? panGain (p.inputPan, 0) : 1.0f), dbToGain (p.inputGain) * panGain (p.inputPan, 1) };
    const float targetOut[2] = { dbToGain (p.outputGain) * (stereo ? panGain (p.outputPan, 0) : 1.0f), dbToGain (p.outputGain) * panGain (p.outputPan, 1) };

    SibilanceDetector::Settings detection;
    detection.vocal = p.detection == DeEsserParameters::singleVocal;
    detection.triggerOnAll = detection.vocal && p.threshold <= Constants::kMinThreshold;

    const int hold = (int) (0.006 * rate);
    const float release = (float) (1.0 - std::exp (-1.0 / (0.018 * rate)));
    const int latency = getLatencySamples();

    // 1. Input, detection, and the part of the signal to be turned down
    for (int i = 0; i < numSamples; ++i, ++now)
    {
        Frame x {}, key {};
        for (int ch = 0; ch < channels; ++ch)
        {
            const auto c = (size_t) ch;
            rawInput[c].write (now, data[ch][i]);
            x[c] = data[ch][i] * inGain[c].next (targetIn[ch]);
            input[c].write (now, x[c]);
        }

        // The key: this track or the sidechain, then left/right, or towards the middle or the side
        const float ext = external.next (p.scExternal && numSidechainChannels > 0 ? 1.0f : 0.0f);
        for (int ch = 0; ch < channels; ++ch)
        {
            const float other = ext > 0.0f && numSidechainChannels > 0 ? sidechain[std::min (ch, numSidechainChannels - 1)][i] : 0.0f;
            key[(size_t) ch] = x[(size_t) ch] + ext * (other - x[(size_t) ch]);
        }
        const float linkNow = link.next (p.stereoLink);
        const float sideNow = side.next (p.linkMode == DeEsserParameters::sideOnly ? 1.0f : 0.0f);
        const float linked = stereo ? std::min (1.0f, 0.01f * linkNow) : 0.0f;
        const float middleSide = stereo ? std::max (0.0f, 0.01f * linkNow - 1.0f) : 0.0f;
        if (middleSide > 0.0f)
        {
            const float middle = 0.5f * (key[0] + key[1]), sides = 0.5f * (key[0] - key[1]);
            const float only = middle + sideNow * (sides - middle);
            for (auto& k : key)
                k += middleSide * (only - k);
        }

        const float low = lowFrequency.next (p.lowFrequency);
        const float high = std::max (low, highFrequency.next (keyHigh));
        const float rangeNow = range.next (p.range);
        detection.threshold = threshold.next (p.threshold);
        detection.range = rangeNow;

        // A longer lookahead lets the gain move more gently
        const float ahead = lookahead.next (p.lookaheadMs);
        const float attackMs = lookaheadActive ? std::clamp (0.2f * ahead, 0.3f, 2.0f) : 0.3f;
        const float attack = std::min (1.0f, 1000.0f / (attackMs * (float) rate));

        Frame depth {};
        float level = -120.0f;
        for (int ch = 0; ch < channels; ++ch)
        {
            const auto c = (size_t) ch;
            if (now % 32 == 0)
                detectors[c].setBand (low, high);
            depth[c] = detectors[c].process (key[c], detection);
            level = std::max (level, detectors[c].getLevelDb());
        }
        const float deepest = std::max (depth[0], depth[1]);
        for (int ch = 0; ch < channels; ++ch)
        {
            const auto c = (size_t) ch;
            depth[c] = ballistics[c].process (depth[c] + linked * (deepest - depth[c]), hold, attack, release);
            depthLine[c].write (now, depth[c]);
            keyBand[c].write (now, detectors[c].getBandSample());
        }
        meters.pushKey (stereo ? 0.5f * (key[0] + key[1]) : key[0], level);

        const float splitNow = split.next (p.processing == DeEsserParameters::splitBand ? 1.0f : 0.0f);
        Frame band {}, output {}, listenBand {}, shownDepth {};
        if (lookaheadActive)
        {
            Frame delayed {}, wide {};
            for (int ch = 0; ch < channels; ++ch)
            {
                delayed[(size_t) ch] = input[(size_t) ch].read (now - targetDelay);
                wide[(size_t) ch] = input[(size_t) ch].read (now - targetDelay - splitter.getLatencySamples());
            }
            splitter.process (delayed.data(), band.data(), channels, low, splitNow > 0.0f);

            const double at = (double) now - (double) gainDelay + 0.001 * ahead * rate;
            const Frame gainDepth { depthLine[0].read (at), stereo ? depthLine[1].read (at) : 0.0f };
            matrices[(size_t) i] = makeMatrix (gainDepth, rangeNow, middleSide);

            const double atOutput = (double) (now - fullLatency) + 0.001 * ahead * rate;
            for (int ch = 0; ch < channels; ++ch)
            {
                const auto c = (size_t) ch;
                work.setSample (ch, i, wide[c] + splitNow * (band[c] - wide[c]));
                output[c] = input[c].read (now - latency);
                listenBand[c] = keyBand[c].read (now - latency);
                shownDepth[c] = depthLine[c].read (atOutput);
            }
        }
        else
        {
            const auto shelf = shelfCorrection (x, depth, rangeNow, middleSide, low);
            const auto m = makeMatrix (depth, rangeNow, middleSide);
            for (int ch = 0; ch < channels; ++ch)
            {
                const auto c = (size_t) ch;
                const float whole = m.same[c] * x[c] + m.cross * x[1 - c];
                work.setSample (ch, i, whole + splitNow * (shelf[c] - whole));
                output[c] = x[c];
                listenBand[c] = keyBand[c].read (now);
                shownDepth[c] = depth[c];
            }
        }
        dryOut[(size_t) i] = output;
        depthOut[(size_t) i] = shownDepth;
        listenOut[(size_t) i] = listenBand;
    }

    // 2. Turn it down at the higher rate. Gains go in straight lines from sample to sample.
    if (lookaheadActive)
    {
        juce::dsp::AudioBlock<float> block (work.getArrayOfWritePointers(), (size_t) channels, (size_t) numSamples);
        auto fast = oversampler.upsample (block);
        const int factor = oversampler.getFactor();
        float* l = fast.getChannelPointer (0);
        float* r = stereo ? fast.getChannelPointer (1) : nullptr;
        const float step = 1.0f / (float) factor;
        for (int i = 0, j = 0; i < numSamples; ++i)
        {
            const auto& m = matrices[(size_t) i];
            for (int k = 1; k <= factor; ++k, ++j)
            {
                const float t = step * (float) k;
                const float a = lastMatrix.same[0] + t * (m.same[0] - lastMatrix.same[0]);
                if (r == nullptr)
                {
                    l[j] *= a;
                    continue;
                }
                const float b = lastMatrix.same[1] + t * (m.same[1] - lastMatrix.same[1]);
                const float c = lastMatrix.cross + t * (m.cross - lastMatrix.cross);
                const float left = l[j], right = r[j];
                l[j] = a * left + c * right;
                r[j] = b * right + c * left;
            }
            lastMatrix = m;
        }
        oversampler.downsample (block);
    }

    // 3. Put it together
    for (int i = 0; i < numSamples; ++i)
    {
        const auto s = (size_t) i;
        const float fade = outputFade.next (fadeStep);
        const float correctionGain = correctionFade.next (fadeStep);
        const float deltaMix = delta.next (p.delta ? 1.0f : 0.0f);
        const float keyMix = listenKey.next (p.listenSidechain ? 1.0f : 0.0f);
        const float triggerMix = listenTrigger.next (p.listenTrigger ? 1.0f : 0.0f);
        const float bypassMix = bypass.next (p.bypass ? 1.0f : 0.0f);
        const float reduction = range.value * std::max (depthOut[s][0], depthOut[s][1]);

        Frame out {};
        for (int ch = 0; ch < channels; ++ch)
        {
            const auto c = (size_t) ch;
            const float change = correctionGain * work.getSample (ch, i);
            float y = dryOut[s][c] + change;
            if (deltaMix > 0.0f)
                y += deltaMix * (-change - y);
            if (triggerMix > 0.0f)
                y += triggerMix * (listenOut[s][c] * depthOut[s][c] - y);
            if (keyMix > 0.0f)
                y += keyMix * (listenOut[s][c] - y);
            y *= outGain[c].next (targetOut[ch]);
            if (bypassMix > 0.0f)
                y += bypassMix * (rawInput[c].read (now - numSamples + i - latency) - y);
            out[c] = y * fade;
            data[ch][i] = out[c];
        }
        if (! stereo)
            out[1] = out[0];
        meters.pushOutput (stereo ? dryOut[s] : Frame { dryOut[s][0], dryOut[s][0] }, out, reduction);
    }
}
