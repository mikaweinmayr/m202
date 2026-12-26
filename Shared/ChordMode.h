#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

// Turns each incoming key into a chord. Remembers which notes every key
// triggered (so changing the chord type while holding never leaves hanging
// notes) and reference-counts pitches shared between overlapping chords.
class ChordMode
{
public:
    static inline const juce::StringArray names { "Off", "Minor", "Major", "Sus2", "Sus4", "Minor 7", "Major 7",
                                                  "Minor 9", "Major 9", "Add 9", "Stacked 5ths", "Open Minor", "Open Major" };

    void reset()
    {
        refCount.fill (0);
        for (auto& c : active)
            c.count = 0;
    }

    void process (juce::MidiBuffer& midi, int chordType)
    {
        juce::MidiBuffer out;
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            const auto pos = meta.samplePosition;

            if (m.isNoteOn())
            {
                release (m.getNoteNumber(), m.getChannel(), out, pos);
                auto& chord = active[(size_t) m.getNoteNumber()];
                for (const auto interval : intervals ((size_t) juce::jlimit (0, (int) numChords - 1, chordType)))
                {
                    if (interval < 0)
                        break;
                    const auto n = m.getNoteNumber() + interval;
                    if (n > 127)
                        continue;
                    chord.notes[(size_t) chord.count++] = n;
                    if (refCount[(size_t) n]++ == 0)
                        out.addEvent (juce::MidiMessage::noteOn (m.getChannel(), n, m.getVelocity()), pos);
                }
            }
            else if (m.isNoteOff())
            {
                release (m.getNoteNumber(), m.getChannel(), out, pos);
            }
            else
            {
                if (m.isAllNotesOff() || m.isAllSoundOff())
                    reset();
                out.addEvent (m, pos);
            }
        }
        midi.swapWith (out);
    }

private:
    static constexpr size_t numChords = 13;
    static constexpr int maxNotes = 5;

    static const std::array<int, maxNotes>& intervals (size_t type)
    {
        // -1 terminates a chord
        static const std::array<std::array<int, maxNotes>, numChords> table {{
            { 0, -1, -1, -1, -1 },       // Off
            { 0, 3, 7, -1, -1 },         // Minor
            { 0, 4, 7, -1, -1 },         // Major
            { 0, 2, 7, -1, -1 },         // Sus2
            { 0, 5, 7, -1, -1 },         // Sus4
            { 0, 3, 7, 10, -1 },         // Minor 7
            { 0, 4, 7, 11, -1 },         // Major 7
            { 0, 3, 7, 10, 14 },         // Minor 9
            { 0, 4, 7, 11, 14 },         // Major 9
            { 0, 4, 7, 14, -1 },         // Add 9
            { 0, 7, 14, 21, -1 },        // Stacked 5ths
            { 0, 7, 15, 19, 26 },        // Open Minor
            { 0, 7, 16, 19, 26 },        // Open Major
        }};
        return table[type];
    }

    void release (int root, int channel, juce::MidiBuffer& out, int pos)
    {
        auto& chord = active[(size_t) root];
        for (int i = 0; i < chord.count; ++i)
        {
            const auto n = chord.notes[(size_t) i];
            if (refCount[(size_t) n] > 0 && --refCount[(size_t) n] == 0)
                out.addEvent (juce::MidiMessage::noteOff (channel, n), pos);
        }
        chord.count = 0;
    }

    struct ActiveChord { std::array<int, maxNotes> notes {}; int count = 0; };
    std::array<ActiveChord, 128> active {};
    std::array<int, 128> refCount {};
};
