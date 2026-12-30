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

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "parameters/ParameterLayout.h"
#include "parameters/ParameterIDs.h"

AdvancedDeEsserProcessor::AdvancedDeEsserProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                      .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts (*this, nullptr, "AdvancedDeEsserState", ParameterLayout::createLayout()),
      presetManager (apvts),
      midiLearnManager (apvts)
{
    trackLink.setChangeHandler ([this] { updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); });
    parameterReader.init (apvts);
    presetManager.applyUserDefault();
    parameterUndo = std::make_unique<ParameterUndo> (*this, undoManager);
    presetManager.setUndoableChangeHandler ([this] (const std::function<void()>& change)
    {
        parameterUndo->performAsOneStep (change);
    });

    // Some hosts and validators ask for the latency before the first
    // prepareToPlay, so be ready for the usual rate
    engine.setParameters (parameterReader.read());
    engine.prepare (48000.0, 512, 2);
    setLatencySamples (engine.getLatencySamples());

    pfs::SettingsPublisher::Plugin plugin;
    plugin.controls = { ParamIDs::kThreshold, ParamIDs::kRange, ParamIDs::kDetection, ParamIDs::kProcessing,
                        ParamIDs::kLowFrequency, ParamIDs::kHighFrequency, ParamIDs::kStereoLink, ParamIDs::kLookahead,
                        ParamIDs::kLookaheadOn, ParamIDs::kSCExternal, ParamIDs::kInputGain, ParamIDs::kOutputGain };
    plugin.shortNames = { "", "", "Mode", "Band", "From", "To", "", "", "Look On", "Ext. Key", "Input", "Output" };
    plugin.bypass = ParamIDs::kBypass;
    plugin.hostTrack = &hostTrack;
    plugin.describe = [this] (pfs::link::InstanceState& state)
    {
        state.hasReduction = 1;
        state.reductionDb = engine.getMeterData().getReduction();
    };
    settingsPublisher = std::make_unique<pfs::SettingsPublisher> (trackLink, apvts, undoManager, presetManager, plugin);
}

AdvancedDeEsserProcessor::~AdvancedDeEsserProcessor() = default;

const juce::String AdvancedDeEsserProcessor::getName() const
{
    return JucePlugin_Name;
}

void AdvancedDeEsserProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.setParameters (parameterReader.read());
    engine.prepare (sampleRate, samplesPerBlock, getMainBusNumOutputChannels());
    trackLink.prepare (sampleRate);
    setLatencySamples (engine.getLatencySamples());
}

void AdvancedDeEsserProcessor::releaseResources()
{
    engine.reset();
}

bool AdvancedDeEsserProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto main = layouts.getMainOutputChannelSet();
    if (main != layouts.getMainInputChannelSet() || (main != juce::AudioChannelSet::mono() && main != juce::AudioChannelSet::stereo()))
        return false;

    if (layouts.inputBuses.size() > 1)
    {
        const auto sidechain = layouts.getChannelSet (true, 1);
        return sidechain.isDisabled() || sidechain == juce::AudioChannelSet::mono() || sidechain == juce::AudioChannelSet::stereo();
    }
    return true;
}

void AdvancedDeEsserProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    midiLearnManager.processMidi (midiMessages);
    engine.setParameters (parameterReader.read());
    pfs::removeInvalidSamples (buffer);

    auto main = getBusBuffer (buffer, true, 0);
    auto* sidechainBus = getBus (true, 1);
    if (sidechainBus != nullptr && sidechainBus->isEnabled())
    {
        const auto sidechain = getBusBuffer (buffer, true, 1);
        engine.process (main, &sidechain);
    }
    else
    {
        engine.process (main, nullptr);
    }
    trackLink.pushOutput (main);

    // Only turning lookahead on or off changes it
    if (const int latency = engine.getLatencySamples(); latency != getLatencySamples())
        setLatencySamples (latency);
}

juce::AudioProcessorParameter* AdvancedDeEsserProcessor::getBypassParameter() const
{
    // Host bypass drives our own latency-compensated, click-free bypass
    return apvts.getParameter (ParamIDs::kBypass);
}

juce::AudioProcessorEditor* AdvancedDeEsserProcessor::createEditor()
{
    return new AdvancedDeEsserEditor (*this);
}

void AdvancedDeEsserProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    midiLearnManager.saveToState (state);
    presetManager.writeSelection (state);
    state.appendChild (trackLink.toValueTree(), nullptr);
    state.setProperty ("editorWidth", editorWidth.load(), nullptr);
    state.setProperty ("editorHeight", editorHeight.load(), nullptr);
    state.setProperty ("lockGains", presetManager.areGainsLocked(), nullptr);

    // Both A/B slots travel with the session
    {
        const juce::ScopedLock sl (abLock);
        juce::ValueTree ab ("ABState");
        ab.setProperty ("current", currentIsA ? "A" : "B", nullptr);
        const auto& other = currentIsA ? stateB : stateA;
        if (other.isValid())
            ab.appendChild (other.createCopy(), nullptr);
        state.appendChild (ab, nullptr);
    }
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AdvancedDeEsserProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        midiLearnManager.loadFromState (state);

        // Name and priority on the track link (absent in older sessions)
        auto linkTree = state.getChildWithName (pfs::TrackLink::stateType);
        trackLink.fromValueTree (linkTree);
        if (linkTree.isValid())
            state.removeChild (linkTree, nullptr);

        editorWidth = state.getProperty ("editorWidth", 0);
        editorHeight = state.getProperty ("editorHeight", 0);
        presetManager.setGainsLocked (state.getProperty ("lockGains", false));

        if (auto ab = state.getChildWithName ("ABState"); ab.isValid())
        {
            const juce::ScopedLock sl (abLock);
            currentIsA = ab.getProperty ("current", "A").toString() != "B";
            stateA = stateB = {};
            (currentIsA ? stateB : stateA) = ab.getChild (0).createCopy();
            state.removeChild (ab, nullptr);
        }

        apvts.replaceState (state);
        presetManager.readSelection (state);
    }
}

void AdvancedDeEsserProcessor::toggleAB()
{
    const juce::ScopedLock sl (abLock);
    (currentIsA ? stateA : stateB) = apvts.copyState();
    const auto& next = currentIsA ? stateB : stateA;
    if (next.isValid())
        apvts.replaceState (next.createCopy());
    currentIsA = ! currentIsA;
}

void AdvancedDeEsserProcessor::copyToOtherSlot()
{
    const juce::ScopedLock sl (abLock);
    (currentIsA ? stateB : stateA) = apvts.copyState();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AdvancedDeEsserProcessor();
}
