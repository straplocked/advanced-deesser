/*
 * Advanced De-Esser - Open-source de-esser plugin
 * Copyright (C) 2026 Advanced De-Esser contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Not a test: runs a recording through the plugin to judge the detection.
 *
 *   AdvancedDeEsserVoiceReport in.wav out.wav [parameter=value ...]
 *
 * Prints one line per 10 ms: time, input level and gain reduction in dB, with
 * the latency taken out.
 */
#include <juce_audio_formats/juce_audio_formats.h>
#include "PluginProcessor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    if (argc < 3)
        return 1;
    const auto directory = juce::File::getCurrentWorkingDirectory();
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    const std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (directory.getChildFile (argv[1])));
    if (reader == nullptr)
        return 1;

    AdvancedDeEsserProcessor processor;
    for (int i = 3; i < argc; ++i)
    {
        const juce::String setting (argv[i]);
        if (auto* parameter = processor.getAPVTS().getParameter (setting.upToFirstOccurrenceOf ("=", false, false)))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (setting.fromFirstOccurrenceOf ("=", false, false).getFloatValue()));
    }
    constexpr int block = 256;
    processor.setRateAndBufferSizeDetails (reader->sampleRate, block);
    processor.prepareToPlay (reader->sampleRate, block);
    const int latency = processor.getLatencySamples();

    const int length = (int) reader->lengthInSamples;
    juce::AudioBuffer<float> audio (2, length + latency);
    audio.clear();
    reader->read (&audio, 0, length, 0, true, true);
    if (reader->numChannels == 1)
        audio.copyFrom (1, 0, audio, 0, 0, length);

    juce::MidiBuffer midi;
    int point = 0;
    for (int at = 0; at < audio.getNumSamples(); at += block)
    {
        juce::AudioBuffer<float> part (audio.getArrayOfWritePointers(), 2, at, std::min (block, audio.getNumSamples() - at));
        processor.processBlock (part, midi);
        processor.getMeterData().readHistory ([&] (const ScrollingHistoryPoint& p)
        {
            std::printf ("%.3f %.1f %.2f\n", 0.01 * point++ - latency / reader->sampleRate, (double) p.inputLevel, (double) p.gainReduction);
        });
    }

    const auto file = directory.getChildFile (argv[2]);
    file.deleteFile();
    std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
    if (stream == nullptr)
        return 1;
    const auto options = juce::AudioFormatWriterOptions().withSampleRate (reader->sampleRate).withNumChannels (2).withBitsPerSample (24);
    if (const auto writer = juce::WavAudioFormat().createWriterFor (stream, options))
        writer->writeFromAudioSampleBuffer (audio, latency, length);
    return 0;
}
