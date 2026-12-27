# How the sound engine works

Code: `source/dsp/`. `DeEsserEngine` does the routing, `SibilanceDetector` decides, `BandSplitter` separates the highs.

```
input gain/pan -+-> key (or external sidechain) -> detector -> depth 0..1
                +-> delay ----------------------------------------(+)-> output gain/pan -> bypass
                +-> [highs only] -> oversample -> x (gain - 1) -> down -^
```

The engine makes what is to be taken away and adds it to the delayed input. While nothing triggers there is nothing to add, so the output equals the input bit for bit. Filters and oversampling only ever touch the part that is removed.

## Detection

The key passes a band filter, 24 dB per octave on both sides.

- **Allround** compares the level in the band with the threshold. The further above it, the more is taken away, up to the Range.
- **Single Vocal** also compares the band with the voice below it. An "s" is noise with nearly all its energy up high, a vowel is the reverse. How far that balance tips sets the share of the Range that is applied, which is why quiet and loud "s" sounds lose the same.

The result is held for 6 ms and then released with a time constant of 18 ms, so noise does not make the gain flutter.

## Latency

With lookahead on, the latency is always the sum of the 15 ms maximum, the band split and the longest oversampling filter. No control changes it, so everything can be automated while the music plays. With lookahead off it is zero.

## Split Band

- With lookahead: a linear-phase split whose two parts add up to exactly the delayed input.
- Without lookahead: two first-order shelves in a row that open and close with the reduction. No latency, gentler slope, some phase shift while it works.

## Threads

The audio thread takes no locks and allocates nothing after `prepare()`. Meter values and display history reach the window through atomics and lock-free buffers.

## Tests

`tests/DeEsserTests.cpp` checks the statements on this page at the level of the sound. `tests/ConformanceTests.cpp` runs the shared plugin tests from pfs-core.
`tests/VoiceReport.cpp` (target `AdvancedDeEsserVoiceReport`) runs a recording through the engine and writes the reduction over time, for tuning by numbers.
