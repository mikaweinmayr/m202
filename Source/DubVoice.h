#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

struct DubParams
{
    float tone  = 0.45f; // filter cutoff
    float reso  = 0.3f;
    float decay = 0.35f; // stab length

    static float decaySeconds (float decay) { return 0.06f + decay * decay * 1.8f; }
    static float cutoffHz (float tone)      { return 120.0f * std::exp2 (tone * 6.2f); } // 120 Hz .. ~8.8 kHz
};

struct DubSound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};

// One chord note of a dub stab: two detuned saws -> resonant lowpass with a
// short filter "pluck" -> decaying amplitude. Each note sits at its own
// stereo position so chords spread out.
class DubVoice : public juce::SynthesiserVoice
{
public:
    DubVoice (const DubParams& params, int seed);

    bool canPlaySound (juce::SynthesiserSound* s) override { return dynamic_cast<DubSound*> (s) != nullptr; }
    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int pitchWheel) override;
    void stopNote (float velocity, bool allowTailOff) override;
    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}
    void renderNextBlock (juce::AudioBuffer<float>& output, int startSample, int numSamples) override;
    void setCurrentPlaybackSampleRate (double newRate) override;

private:
    const DubParams& params;
    juce::Random rng;
    double sampleRate = 44100.0;

    float freq = 220.0f, velocityGain = 1.0f, panL = 0.7f, panR = 0.7f;
    float phase1 = 0.0f, phase2 = 0.0f;
    float ampEnv = 0.0f, filterEnv = 0.0f;
    bool attacking = false, released = false;
    float ic1 = 0.0f, ic2 = 0.0f; // SVF state
    int filterCounter = 0;
    float a1 = 1.0f, a2 = 0.0f, a3 = 0.0f;
};
