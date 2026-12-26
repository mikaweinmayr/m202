#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr int numVoices = 16;
    // dub chords, as indices into ChordMode's table
    constexpr int chordIndices[] { 5, 7, 11, 4, 10 }; // Minor 7, Minor 9, Open Minor, Sus4, Stacked 5ths
    // scales, as indices into getScales()
    constexpr int scaleIndices[] { 1, 3, 4, 7, 11 };  // Minor, Dorian, Phrygian, Minor Pentatonic, Root + 5th
    constexpr double rateBeats[] { 1.0, 0.5, 0.25 };

    template <typename T, size_t N>
    T pick (const T (&table)[N], float index) { return table[juce::jlimit (0, (int) N - 1, (int) index)]; }
}

const juce::StringArray M202Processor::chordNames { "Minor 7", "Minor 9", "Open Minor", "Sus 4", "Stacked 5ths" };
const juce::StringArray M202Processor::scaleNames { "Minor", "Dorian", "Phrygian", "Minor Pent.", "Root + 5th" };

M202Processor::M202Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (int i = 0; i < numVoices; ++i)
        synth.addVoice (new DubVoice (voiceParams, 2020 + i * 31));
    synth.addSound (new DubSound());
}

juce::AudioProcessorValueTreeState::ParameterLayout M202Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto unit = [&] (const char* id, const char* name, float def)
    {
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0.0f, 1.0f), def));
    };

    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ParamID::chord, 1 }, "Chord", chordNames, 0));
    unit (ParamID::tone,  "Tone", 0.45f);
    unit (ParamID::reso,  "Reso", 0.3f);
    unit (ParamID::decay, "Decay", 0.3f);

    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ParamID::autoMelody, 1 }, "Auto Melody", false));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { ParamID::genSeed, 1 }, "Melody", 0, 999, 202));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ParamID::mutate, 1 }, "Mutate (click)", false));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ParamID::scale, 1 }, "Scale", scaleNames, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ParamID::rate, 1 }, "Rate", juce::StringArray { "1/4", "1/8", "1/16" }, 1));

    unit (ParamID::echo,  "Echo", 0.45f);
    unit (ParamID::space, "Space", 0.4f);
    unit (ParamID::pump,  "Pump", 0.4f);
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { ParamID::volume, 1 }, "Volume",
                                                        juce::NormalisableRange<float> (-30.0f, 6.0f), -3.0f));

    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { ParamID::tempo, 1 }, "Tempo (no host/clock)",
                                                        juce::NormalisableRange<float> (60.0f, 200.0f, 0.1f), 122.0f));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ParamID::midiChannel, 1 }, "MIDI Input Ch",
                                                         juce::StringArray { "Omni", "1", "2", "3", "4", "5", "6", "7", "8",
                                                                             "9", "10", "11", "12", "13", "14", "15", "16" }, 0));
    return l;
}

void M202Processor::prepareToPlay (double newSampleRate, int)
{
    sampleRate = newSampleRate;
    synth.setCurrentPlaybackSampleRate (sampleRate);
    chordMode.reset();
    generator.prepare (sampleRate);
    tempoSync.prepare (sampleRate);
    ducker.prepare (sampleRate);
    echo.prepare (sampleRate);
    space.prepare (sampleRate);
    lastMutateButton = get (ParamID::mutate) > 0.5f;
}

bool M202Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void M202Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const auto numSamples = buffer.getNumSamples();

    voiceParams.tone  = get (ParamID::tone);
    voiceParams.reso  = get (ParamID::reso);
    voiceParams.decay = get (ParamID::decay);

    // --- MIDI: kick triggers (ch 16) out, channel filter, tempo
    ducker.extractTriggers (midi, 16);
    filterMidiChannel (midi, (int) get (ParamID::midiChannel));
    const auto transport = tempoSync.process (midi, numSamples, getPlayHead(), get (ParamID::tempo));
    displayBpm = (float) transport.bpm;
    displaySource = (int) tempoSync.getSource();

    // --- auto melody (hold a key = root) -> every note becomes a chord
    const auto mutateButton = get (ParamID::mutate) > 0.5f;
    if (mutateButton != lastMutateButton)
    {
        generator.mutate();
        lastMutateButton = mutateButton;
    }

    Generator::Settings gen;
    gen.enabled   = get (ParamID::autoMelody) > 0.5f;
    gen.stepBeats = pick (rateBeats, get (ParamID::rate));
    gen.gate      = 0.3f;
    gen.seed      = (int) get (ParamID::genSeed);
    gen.scale     = &getScales()[(size_t) pick (scaleIndices, get (ParamID::scale))];
    generator.process (midi, numSamples, gen, transport);

    chordMode.process (midi, pick (chordIndices, get (ParamID::chord)));
    synth.renderNextBlock (buffer, midi, 0, numSamples);

    // --- dub echo (3/16), space, pump, volume
    const auto echoAmt = get (ParamID::echo);
    echo.process (buffer, (float) (0.75 * 60.0 / juce::jmax (20.0, transport.bpm)), 0.35f + echoAmt * 0.5f, echoAmt * 0.7f);

    const auto spaceAmt = get (ParamID::space);
    space.process (buffer, spaceAmt * 0.6f, 0.6f + 0.35f * spaceAmt, 2.0f + spaceAmt * 6.0f, 0.55f, 0.0f);

    ducker.process (buffer, get (ParamID::pump), 2.0f, 200.0f);

    const auto gain = juce::Decibels::decibelsToGain (get (ParamID::volume));
    for (int ch = 0; ch < 2; ++ch)
    {
        auto* d = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
            d[i] = std::tanh (d[i] * gain);
    }
}

juce::AudioProcessorEditor* M202Processor::createEditor()
{
    return createM202Editor (*this);
}

void M202Processor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void M202Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new M202Processor();
}
