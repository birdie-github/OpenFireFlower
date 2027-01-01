# OpenFireFlower

A project to bring **magna’s FireFlower** to the web and to Linux, Windows, macOS and Android through an independent implementation.

**Status** — The headless C++17 core runs a seeded automatic show with seven selectors, four detail levels, two burst generations, companions, embers, flashes and persistent trails. The optional desktop player renders the show in a resizable OpenGL window.

## Run the desktop player

Install a C++17 compiler, CMake and SDL3 development files (3.2 or newer). Use a driver supporting OpenGL 3.3 core. From the repository root run

```sh
cmake -S . -B ../desktop -DCMAKE_BUILD_TYPE=Release -DOPENFIREFLOWER_DESKTOP=ON
cmake --build ../desktop --parallel
../desktop/openfireflower
```

The show starts automatically at Medium detail. Allow up to three seconds for the first launch. Pass an unsigned 32-bit seed as the sole argument to change the sequence. The default is 2027.

| Key | Action |
| --- | --- |
| Space | Pause or resume |
| C | Hold or release the camera while physics continues |
| R | Restart the current scene with the same seed and reset the camera |
| 0 | Automatic show |
| 1, 2, 3 | Vertical shell with sphere, ring or narrow band |
| 4, 5, 6 | Carriers with companion, long glitter or comet |
| Esc | Exit |

Run `../desktop/openfireflower --smoke` to check rendering and replay in a temporary window. See the [backend notes](docs/RENDERING.md#desktop-development-build) for requirements and test coverage.

## Build and test

Use CMake 3.15 or later and a C++17 compiler. The core has no external dependencies. From the repository root run

```sh
cmake -S . -B ../build
cmake --build ../build
(cd ../build && ctest --output-on-failure)
```

Run `../build/show_stats` to reproduce the [headless statistics report](docs/SHOW_STATS.md). It samples recipes without opening a window.

For automatic playback construct `Show(seed, detail, capacity)` and call `tick()` exactly 60 times per simulated second. It returns each scheduled launch even when capacity prevents admission. Inspect `simulation().particles()` for the live population. The default detail is Medium. Use `settings(detail).sprite_scale` for presentation.

For replay record the revision, sampler version, 32-bit seed, detail, capacity, `phase()` and `elapsed()` tick count. Recreate the show and advance from tick zero. The timing stream draws the initial phase even when a fixture supplies one. Recipe and particle streams use separate seeds derived by XOR with `0xa511e9b3` and `0x63d83595` respectively. Particle culling can change the picture without shifting the launch sequence.

For a manual flight, construct `Simulation(seed, capacity)`, call `launch(position, velocity, recipe)` between ticks and advance with `tick()` at 60 Hz. Inspect `particles()` before the next mutation. Each `Recipe` specifies counts, colors and trail settings. Carriers draw individual child counts unless overridden for a fixture. The simulation defaults to 38,000 live particles. Under pressure shells and carriers take priority, then flashes, stars and finally embers and motes. `dropped()` counts rejected births and evictions. Missed deposits never carry over.

For a repeatable burst, pass the detonation to `Burst` with a seeded `Sampler`, shape, count, primary color and envelope. Sampler v1 uses C++ `std::mt19937` with a 32-bit seed and scales each output by 2⁻³². Equal bounds consume no draw. The first group uses direct bloom lifetimes of 2–2.5 seconds rounded up to whole ticks. Advance it starting on the tick after detonation.

## The original

FireFlower is a Japanese OpenGL screensaver for Windows. A shell climbs through a black sky, slows and opens into a sphere or a tilted ring. Sometimes each bright point opens again. Other shells leave hundreds of cooling sparks suspended along their paths. As the viewpoint moves, a thin line can resolve into a circle seen almost edge-on.

The original documentation credits **magna** and dates the project to August 1999. The Japanese readme for the preliminary 1.70a release records an update on January 5, 2002. Its English companion describes the older 1.62 release. The 1.70a notes say the landscape option was disabled. We use 1.70a as the reference for the fireworks.

The goal is to retain the timing, depth, variety and changing brightness that make the show distinctive. A fast renderer should let dense displays keep their rhythm. No recordings, server, external textures or network access should be necessary during playback.

## Working documents

| Start here | Purpose |
| --- | --- |
| [Algorithm specification](docs/SPECIFICATION.md) | Simulation, show timing, event semantics and numerical examples |
| [Shell families](docs/EFFECTS.md) | How to compose and vary bursts, colors, satellites and trails |
| [Picture formation](docs/RENDERING.md) | Moving camera, projected streaks, procedural light and batching |
| [Validation](docs/VALIDATION.md) | Reproducible tests, visual comparisons and performance measurements |
| [Implementation plan](docs/TASKS.md) | Ordered tasks and completion criteria for each target |
| [Contributor instructions](AGENTS.md) | How to start a fresh implementation session |

## Workflow

1. Describe a behavior in mathematical or observable terms. Record the evidence and any uncertainty.
2. Implement it independently in the shared simulation or rendering layer. Keep platform integration small.
3. Run a deterministic test and inspect the moving result. Compare timing, silhouettes and brightness distributions. Record differences before tuning.
4. Update the task list with the evidence. Keep the same reference scenes on every platform.

The proposed baseline is a C++17 core with a batched renderer, compiled to WebAssembly for the web and native code elsewhere. See [the plan](docs/TASKS.md) for the platform boundaries and dependency budget.

## Credit and provenance

All credit for the original FireFlower goes to **magna**. This is an unofficial preservation effort. No endorsement or affiliation is implied.

The specification draws on the supplied release documentation, technical analysis of the 1.70a executable and measurements from a separate experimental translation. The latter was useful for testing hypotheses. It has known differences from the Windows program and is excluded from the implementation inputs. We have not validated the entire specification against native playback. This is an independent implementation plan with a disclosed analysis history, not a claim of an entirely black-box study.

Keep the original executable, translated routines, resource data and extracted artwork out of this repository. Create new source and procedural artwork. The original distribution describes FireFlower as freeware. We claim no rights to license the original. MIT is proposed for independently authored project code, subject to the maintainer’s license decision.

If you are magna or have a public way to reach the author, we would love to hear from you through a [GitHub issue](https://github.com/birdie-github/OpenFireFlower/issues). Please keep private contact details private.
