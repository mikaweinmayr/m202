# m202

A simple dub-techno chord-stab synthesizer (AU / VST3 / standalone) that turns every note into a chord and can play chord progressions by itself.

![m202](docs/screenshot.png)

## What it does

m202 makes the short, filtered chord stabs typical of dub techno. Every note you play becomes a whole chord (minor 7th, minor 9th, open voicings and more). Each chord note is two slightly detuned saw waves through a resonant lowpass filter with a short "pluck", and the notes are spread across the stereo field.

Turn on **auto** and hold a single key: m202 generates a chord progression in the chosen scale by itself, rooted on that key. The **melody** number picks the pattern, **new** jumps to a random one and **mutate** varies the current one a little.

A dotted dub echo, a reverb and a sidechain-style "pump" are built in. m202 follows your DAW's tempo, or incoming MIDI clock, so the echo and the patterns stay in time.

The interface is deliberately minimal: one knob (the filter) and faders for everything else. It resizes freely, works in fullscreen and can float as a thin strip on top of other apps (standalone, macOS).

## Parameters

All parameters can be automated from your DAW.

| Parameter | Range | What it does |
|---|---|---|
| **chord** | Minor 7, Minor 9, Open Minor, Sus 4, Stacked 5ths | The chord that every played note turns into. |
| **tone** | 0–100 % (≈ 120 Hz – 8.8 kHz) | Filter cutoff: dark and muffled to bright and open. |
| **reso** | 0–100 % | Filter resonance. |
| **decay** | 0–100 % (≈ 60 ms – 1.9 s) | Length of each stab. |
| **auto** | off / on | Plays chord progressions by itself while you hold a key (the key sets the root). |
| **melody** | 0–999 | Which auto pattern is played. Every number is a different progression. |
| **new** | button | Jumps to a random melody number. |
| **mutate** | button | Varies the current pattern slightly. |
| **scale** | Minor, Dorian, Phrygian, Minor Pent., Root + 5th | Scale used by the auto pattern. |
| **rate** | 1/4, 1/8, 1/16 | Step length of the auto pattern. |
| **echo** | 0–100 % | Dotted-eighth (3/16) ping-pong echo; more echo also means more repeats. |
| **space** | 0–100 % | Reverb amount, size and length. |
| **pump** | 0–100 % | How deep the sound ducks on each kick trigger (see *Sync and sidechain*). |
| **volume** | −30 to +6 dB | Output level (with a soft safety limiter). |
| **tempo** | 60–200 BPM | Tempo used when there is no DAW tempo and no MIDI clock. |
| **midi ch** | Omni, 1–16 | Which MIDI channel m202 listens to. |

## Getting started

### Requirements

- **macOS** (tested on macOS 13). Windows and Linux should work with the same steps but are untested.
- [CMake](https://cmake.org) 3.22 or newer and [Git](https://git-scm.com).
- A C++17 compiler: Xcode or the Xcode Command Line Tools on macOS (`xcode-select --install`), Visual Studio 2022 on Windows, GCC or Clang on Linux (plus the [JUCE Linux dependencies](https://github.com/juce-framework/JUCE/blob/master/docs/Linux%20Dependencies.md)).
- An internet connection for the first build: the [JUCE](https://juce.com) framework is downloaded automatically.

### Download and build

```sh
git clone https://github.com/mikaweinmayr/m202.git
cd m202
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The first build takes a few minutes.

### Install

On macOS the build copies the plugins into your user plugin folders automatically:

- Audio Unit: `~/Library/Audio/Plug-Ins/Components/m202.component`
- VST3: `~/Library/Audio/Plug-Ins/VST3/m202.vst3`

On Windows and Linux the VST3 is in `build/M202_artefacts/Release/VST3/`; copy it into your VST3 folder if it was not copied automatically.

### Start

- **In a DAW:** rescan your plugins and load **m202** as an instrument. In FL Studio on macOS: *Options → Manage plugins → Find installed plugins*, then mark m202 as a favourite.
- **Standalone:** open `build/M202_artefacts/Release/Standalone/m202.app` (macOS) or the `m202` executable on other systems. All MIDI inputs are opened automatically; use the **audio/midi** button to change the audio output or MIDI settings.

Then play a note, or turn on **auto** and hold one key.

### Sync and sidechain

- **Tempo:** m202 uses the DAW's tempo. Without a DAW it follows incoming **MIDI clock** (24 pulses per quarter note; a MIDI *Start* message resets to the downbeat), and otherwise the **tempo** parameter.
- **Pump:** notes on **MIDI channel 16** are never played. Each one ducks the sound instead, like a sidechained kick. Send your kick pattern on channel 16 and set **pump** to taste.

## License

m202 is free software, released under the **GNU Affero General Public License v3.0** (see [LICENSE](LICENSE)).

It is built with [JUCE](https://juce.com) (© Raw Material Software Limited), which is used under its AGPLv3 open-source licence. JUCE is not included in this repository; it is downloaded from the official JUCE repository when you build.

## Trademarks

VST is a registered trademark of Steinberg Media Technologies GmbH. Audio Units and macOS are trademarks of Apple Inc. FL Studio is a trademark of Image-Line Software. They are used here only to describe compatibility; this project is not affiliated with or endorsed by any of these companies.
