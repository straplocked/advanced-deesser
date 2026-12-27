# Parameters

All parameters can be automated and, on a right-click, assigned to a MIDI controller. The IDs are fixed, because saved sessions use them.

## Detection

| Control | ID | Range | Default | What it does |
|---|---|---|---|---|
| Threshold | `threshold` | -60 to 0 dB | -36 dB | Level in the band from which it reacts. In Single Vocal the lowest setting shows -∞: no "s" is too quiet |
| Detection | `detection` | Single Vocal, Allround | Single Vocal | How it decides, see [dsp.md](dsp.md) |
| Low, High Frequency | `low_freq`, `high_freq` | 2 to 20 kHz | 5 kHz, 14 kHz | The band it listens to. The low edge is also where Split Band starts |
| External | `sc_external` | off, on | off | Another track triggers, through the sidechain input |

## Processing

| Control | ID | Range | Default | What it does |
|---|---|---|---|---|
| Range | `range` | 0 to 24 dB | 6 dB | The most that is taken away |
| Processing | `processing` | Wide Band, Split Band | Wide Band | Turns down everything, or only the highs |
| Lookahead On | `lookahead_on` | off, on | on | Off: no latency, and no oversampling |
| Lookahead | `lookahead` | 0 to 15 ms | 10 ms | How early the reduction starts. Moving it does not change the latency |
| Stereo Link | `stereo_link` | 0 to 200 % | 100 % | 0: each side on its own. 100: both alike. Above: more and more only the middle or only the sides |
| Link Mode | `link_mode` | Mid Only, Side Only | Mid Only | Which of the two, for a link above 100 % |
| Oversampling | `oversample` | 1x, 2x, 4x | 1x | Less aliasing from fast reductions |

## Levels

| Control | ID | Range | Default |
|---|---|---|---|
| Input, Output | `input_gain`, `output_gain` | -36 to +36 dB | 0 dB |
| In Pan, Out Pan | `input_pan`, `output_pan` | -100 to 100 % | 0 |

## Listening and view

| Control | ID | What it does |
|---|---|---|
| Listen | `listen_sidechain` | Plays the band the detector hears |
| Listen to what triggers | `listen_trigger` | Plays only the sounds it reacts to |
| Delta | `delta` | Plays what is taken away |
| Bypass | `bypass` | The delayed input, without a click |
| Display | `display_mode` | Speed of the scrolling display |
| Mini view | `compact_mode` | Smaller window |
