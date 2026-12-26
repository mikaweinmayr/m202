#include "DubVoice.h"

namespace
{
    inline float polyBlep (float t, float dt)
    {
        if (t < dt)        { t /= dt; return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }

    constexpr float voiceLevel = 0.45f;
    constexpr float detune = 0.004f; // ~7 cents each way
}

DubVoice::DubVoice (const DubParams& p, int seed) : params (p), rng (seed) {}

void DubVoice::setCurrentPlaybackSampleRate (double newRate)
{
    juce::SynthesiserVoice::setCurrentPlaybackSampleRate (newRate);
    if (newRate > 0.0)
        sampleRate = newRate;
}

void DubVoice::startNote (int midiNote, float velocity, juce::SynthesiserSound*, int)
{
    freq = (float) juce::MidiMessage::getMidiNoteInHertz (midiNote);
    velocityGain = 0.5f + 0.5f * velocity;

    // spread chord notes across the stereo field by pitch class
    const auto pan = (float) ((midiNote % 5) - 2) * 0.22f;
    const auto angle = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
    panL = std::cos (angle);
    panR = std::sin (angle);

    phase1 = rng.nextFloat();
    phase2 = rng.nextFloat();
    ampEnv = 0.0f;
    filterEnv = 1.0f;
    attacking = true;
    released = false;
    ic1 = ic2 = 0.0f;
    filterCounter = 0;
}

void DubVoice::stopNote (float, bool allowTailOff)
{
    if (allowTailOff)
    {
        released = true;
    }
    else
    {
        ampEnv = 0.0f;
        clearCurrentNote();
    }
}

void DubVoice::renderNextBlock (juce::AudioBuffer<float>& output, int startSample, int numSamples)
{
    if (! isVoiceActive())
        return;

    const auto sr = (float) sampleRate;
    const auto decaySecs = DubParams::decaySeconds (params.decay);
    const auto attackInc = 1.0f / (0.002f * sr);
    const auto decayCoef = std::exp (-4.6f / (decaySecs * sr));
    const auto releaseCoef = std::exp (-4.6f / (juce::jmin (decaySecs, 0.25f) * sr));
    const auto filterCoef = std::exp (-4.6f / (juce::jmin (decaySecs, 0.35f) * sr));
    const auto inc1 = juce::jmin (0.45f, freq * (1.0f - detune) / sr);
    const auto inc2 = juce::jmin (0.45f, freq * (1.0f + detune) / sr);
    const auto baseCutoff = DubParams::cutoffHz (params.tone) * (0.6f + 0.4f * velocityGain);
    const auto k = 2.0f - 1.85f * params.reso;

    auto* outL = output.getWritePointer (0);
    auto* outR = output.getNumChannels() > 1 ? output.getWritePointer (1) : nullptr;

    for (int i = startSample; i < startSample + numSamples; ++i)
    {
        if (attacking)
        {
            ampEnv += attackInc;
            if (ampEnv >= 1.0f) { ampEnv = 1.0f; attacking = false; }
        }
        else
        {
            ampEnv *= released ? releaseCoef : decayCoef;
        }
        filterEnv *= filterCoef;

        if (! attacking && ampEnv < 1.0e-4f)
        {
            clearCurrentNote();
            break;
        }

        // two detuned band-limited saws
        const auto s1 = 2.0f * phase1 - 1.0f - polyBlep (phase1, inc1);
        const auto s2 = 2.0f * phase2 - 1.0f - polyBlep (phase2, inc2);
        phase1 += inc1; if (phase1 >= 1.0f) phase1 -= 1.0f;
        phase2 += inc2; if (phase2 >= 1.0f) phase2 -= 1.0f;

        // resonant lowpass with a short "pluck" on the cutoff
        if (--filterCounter <= 0)
        {
            filterCounter = 8;
            const auto fc = juce::jlimit (30.0f, sr * 0.45f, baseCutoff * std::exp2 (2.5f * filterEnv));
            const auto g = std::tan (juce::MathConstants<float>::pi * fc / sr);
            a1 = 1.0f / (1.0f + g * (g + k));
            a2 = g * a1;
            a3 = g * a2;
        }
        const auto x = 0.5f * (s1 + s2);
        const auto v3 = x - ic2;
        const auto v1 = a1 * ic1 + a2 * v3;
        const auto v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;

        const auto y = v2 * ampEnv * velocityGain * voiceLevel;
        if (outR != nullptr)
        {
            outL[i] += y * panL;
            outR[i] += y * panR;
        }
        else
        {
            outL[i] += y;
        }
    }
}
