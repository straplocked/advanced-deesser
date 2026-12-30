# Advanced De-Esser

[![License: GPL-3.0](https://img.shields.io/badge/License-GPL--3.0--or--later-blue.svg)](LICENSE)

Turns down sharp "s", "sh" and "t" sounds in a voice, and other harsh highs, without dulling the rest. An open-source plugin (VST3, AU, CLAP, standalone) built with [JUCE 8](https://juce.com/).

![Advanced De-Esser](docs/images/plugin-screenshot.png)

Teal shows what is taken away, green what comes out:

![De-essing a voice](docs/images/de-essing.gif)

## Quick start

1. Put it on the vocal. The default settings suit most voices, or pick a preset from "Vocals".
2. Set **Range** to how much an "s" should lose. 4 to 8 dB sounds natural on most voices.
3. If soft "s" sounds slip through, lower **Threshold**. At its lowest setting every "s" is caught, however quiet.
4. Unsure what it reacts to? Turn on **Listen to what triggers**: you should hear only the "s" sounds.

## Features

- **Single Vocal** recognises an "s" by its balance of highs and body, so quiet and loud ones are treated alike and bright vowels stay
- **Allround** reacts to any level in the band: cymbals, guitars, synths, whole mixes
- **Wide Band** turns the whole signal down, **Split Band** only the highs
- **Lookahead** up to 15 ms, or off for no latency at all. Split Band works without latency too
- **Untouched audio stays untouched**: while nothing triggers, the output is the delayed input, bit for bit, also with oversampling
- **Sidechain display** with the live spectrum: drag the edges of the band, listen to it, or trigger from another track
- **Stereo Link** from 0 to 100 %, and up to 200 % to work on only the middle or only the sides
- **Oversampling** 2x and 4x, linear phase, without a change in latency
- **Input and output** level and pan, **Delta** to hear what is taken away
- **34 presets** for vocals, talk and comedy, drums, guitars, keys, buses, jams, mastering and live, and your own with [import and export](docs/presets.md)
- Undo/redo, A/B, MIDI learn, resizable window, mini view, a help text for every control
- **Track link**: shares its track's spectrum, so the Clashes panel of Advanced EQ and Advanced MB can include it
- **[All plugins in one window](https://github.com/straplocked/pfs-core/blob/main/docs/all-plugins.md):** see and change the Advanced plugins of every track from here

![Mini view](docs/images/compact-mode.png)

## Building

Needs CMake 3.25+ and a C++20 compiler. Details: [docs/building.md](docs/building.md).

```bash
git clone --recurse-submodules https://github.com/straplocked/advanced-deesser.git
cd advanced-deesser
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

On macOS this makes universal plugins and copies them to `~/Library/Audio/Plug-Ins/`.

## Documentation

- [Parameters](docs/parameters.md)
- [Presets](docs/presets.md)
- [How the sound engine works](docs/dsp.md)
- [Building and testing](docs/building.md)
- [Contributing](CONTRIBUTING.md)

## License

[GNU General Public License v3.0 or later](LICENSE).
