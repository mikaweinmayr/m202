#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "ChordMode.h"
#include "DubVoice.h"
#include "Ducker.h"
#include "Effects.h"
#include "Generator.h"
#include "MidiChannelFilter.h"
#include "Params.h"
#include "TempoSync.h"

// m202: a simple dub-techno chord stab synth. Every note becomes a chord;
// the shared generator plays chord progressions by itself; dub echo and
// space do the rest.
class M202Processor : public juce::AudioProcessor
{
public:
    M202Processor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    std::atomic<float> displayBpm { 120.0f };
    std::atomic<int> displaySource { (int) TempoSync::Source::internal };

    static const juce::StringArray chordNames, scaleNames;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float get (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    double sampleRate = 44100.0;
    DubParams voiceParams;
    juce::Synthesiser synth;
    ChordMode chordMode;
    Generator generator;
    TempoSync tempoSync;
    Ducker ducker;
    PingPongDelay echo;
    ShimmerReverb space;
    bool lastMutateButton = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (M202Processor)
};
