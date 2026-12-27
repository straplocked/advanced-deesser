# CLAUDE.md — Advanced De-Esser

De-esser plugin, JUCE 8.0.18, C++20, GPL-3.0-or-later. One of the Advanced plugins, which share the module `libs/pfs-core`.

## Commands

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DADVANCED_DEESSER_BUILD_TESTS=ON
cmake --build build
build/tests/AdvancedDeEsserTests            # or pass part of a test name
tools/capture_screenshots.sh                # docs/images, Linux only
```

## Rules that are easy to break

- The output is `delayed input + correction`. Untouched audio must stay bit-exact; do not put a filter into the dry path.
- With lookahead on, the latency is constant in every mode. A new control must not change it.
- Audio thread: no locks, no allocation, no I/O. Parameters are read as atomics through `DeEsserParameters`.
- Parameter IDs and the order of choices are part of saved sessions: append, never rename or reorder.
- Shared code (fonts, value text, oversampler, filters, presets, help overlay, MIDI learn, track link) is changed in pfs-core, and all Advanced plugins must keep building.
- `-ffast-math` is on: checks for NaN need the helpers in pfs-core.

## Where things are

| Task | Files |
|---|---|
| Sound | `source/dsp/` (see `docs/dsp.md`) |
| Parameters | `source/parameters/`: `ParameterIDs.h`, `ParameterLayout.cpp`, `DeEsserParameters.h` |
| Presets | `source/presets/FactoryPresets.cpp`; what a preset leaves alone: `PresetManager::isGlobal` |
| Window | `source/PluginEditor.cpp`, `source/ui/components/` |
| Help texts | `source/ui/help/HelpTextDatabase.h` |
| Tests | `tests/DeEsserTests.cpp` (sound), `tests/ConformanceTests.cpp` (shared kit; add new modes to its setups) |

A new parameter also needs a help text, a line in `docs/parameters.md` and, if presets must leave it alone, `isGlobal`. A new preset needs a line in `docs/presets.md`.

## Style

4 spaces, braces on their own line, PascalCase files named after the class, constants with a `k` prefix, GPL header in every source file.

## CI

GitHub Actions builds macOS, Windows and Linux on pushes and pull requests to `main`. It does not run the tests; run them locally.
