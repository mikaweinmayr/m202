#include "PluginEditor.h"

namespace
{
    juce::String formatValue (const juce::String& id, double v)
    {
        using namespace ParamID;
        if (id == tone)
        {
            const auto hz = DubParams::cutoffHz ((float) v);
            return hz >= 1000.0f ? juce::String (hz / 1000.0f, 1) + " khz" : juce::String (juce::roundToInt (hz)) + " hz";
        }
        if (id == decay)
        {
            const auto s = DubParams::decaySeconds ((float) v);
            return s < 1.0f ? juce::String (juce::roundToInt (s * 1000.0f)) + " ms" : juce::String (s, 2) + " s";
        }
        if (id == volume) return juce::String (v, 1) + " db";
        if (id == tempo)  return juce::String (juce::roundToInt (v)) + " bpm";
        return {};
    }
}

juce::AudioProcessorEditor* createM202Editor (M202Processor& p)
{
    using namespace ParamID;
    using K = PanelEditor::Kind;

    const std::vector<PanelEditor::Section> sections {
        { "stab",   { { chord, "chord" }, { tone, "tone" }, { reso, "reso", K::slider }, { decay, "decay", K::slider } } },
        { "melody", { { autoMelody, "auto" }, { genSeed, "melody", K::slider }, { genSeed, "new", K::randomize },
                      { mutate, "mutate", K::clickButton }, { scale, "scale" }, { rate, "rate" } } },
        { "fx",     { { echo, "echo", K::slider }, { space, "space", K::slider }, { pump, "pump", K::slider },
                      { volume, "volume", K::slider } } },
        { "sync",   { { tempo, "tempo", K::slider }, { midiChannel, "midi ch" } } },
    };

    auto status = [&p]
    {
        static const char* sources[] { "host", "midi clock", "internal" };
        return juce::String (sources[juce::jlimit (0, 2, p.displaySource.load())]) + "  "
             + juce::String (p.displayBpm.load(), 1) + " bpm";
    };

    return new PanelEditor (p, p.apvts, PanelTheme::minimalBlack ("m202", "dub stabs"), sections, formatValue, status, 940, 560);
}
