# OpenFireFlower

A project to bring **magna’s FireFlower** to the web and to Linux, Windows, macOS and Android through an independent implementation.

**Status** — The headless C++17 core runs a seeded automatic show with seven selectors, four detail levels, two burst generations, companions, embers, flashes and persistent trails. The browser, desktop and Android players share the same simulation, renderer and shaders.

[View a captured frame and the desktop/browser comparison](docs/CALIBRATION.md). The demo instructions below were verified locally with Mesa and Chrome 151.

## Run the browser demo

Activate an [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html) environment with CMake and Node.js available. The tested build used Emscripten 4.0.20. From the repository root run

```sh
emcmake cmake -S . -B ../web-build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build ../web-build --target web_player --parallel
python3 -m http.server 8000 --bind 127.0.0.1 --directory ../web-build
```

Open [the local show](http://127.0.0.1:8000/OpenFireFlower/) in a WebAssembly and WebGL 2 browser. The first launch takes up to three seconds. Move the pointer, tap the sky or press Tab to reveal the controls. The desktop shortcuts below also work when the sky has focus. Press F or use the fullscreen button where supported. Press Esc to leave fullscreen.

The entire static site is in `../web-build/OpenFireFlower/`. Keep `index.html`, `host.js`, `player.js` and `player.wasm` together. All paths are relative. Serve the Wasm file as `application/wasm` over HTTP or HTTPS. The build does not publish anything. No SDL, CDN or application server is needed for browser playback.

For the optional browser smoke test install Python Playwright and Chromium with `python3 -m pip install playwright` and `python3 -m playwright install chromium`. Run `python3 tests/web_smoke.py ../web-build`. This test starts its own loopback server and uses Chromium software rendering. Playwright is a test dependency only. See the [Emscripten license](https://github.com/emscripten-core/emscripten/blob/4.0.20/LICENSE) for the toolchain and runtime terms.

## Run the desktop player
[Desktop CI](docs/CI.md) builds Windows x64, Ubuntu 22.04 x86-64 and universal macOS test archives with static SDL3. See the [workflow runs](https://github.com/birdie-github/OpenFireFlower/actions/workflows/desktop.yml) for checksums, sizes and test results.

Choose the instructions for your platform. Windows and macOS have been checked at the CMake configuration and C++ syntax stages. Native linking and playback on those systems remain unverified.

| Platform | Build guide | Graphics context |
| --- | --- | --- |
| Linux | [Release archive and runtime dependencies](docs/LINUX.md) | OpenGL 3.3 core |
| Windows x64 | [Visual Studio, SDL3 and portable ZIP](docs/WINDOWS.md) | OpenGL 3.3 core |
| macOS arm64 or x86_64 | [Application bundle and Retina checks](docs/MACOS.md) | OpenGL 4.1 core |

### Linux desktop build

Install a C++17 compiler, CMake and SDL3 development files (3.2 or newer). From the repository root run

```sh
cmake -S . -B ../desktop -DCMAKE_BUILD_TYPE=Release -DOPENFIREFLOWER_DESKTOP=ON
cmake --build ../desktop --parallel
../desktop/openfireflower
```

### Desktop controls

The show starts automatically at Medium detail. Allow up to three seconds for the first launch. Pass an unsigned 32-bit seed to change the sequence. The default is 2027.

| Key | Action |
| --- | --- |
| Space | Pause or resume |
| C | Hold or release the camera while physics continues |
| G | Toggle lens ghosts without restarting the scene |
| L | Switch between Medium and Low and restart the scene. Low always suppresses ghosts |
| R | Restart the current scene with the same seed and reset the camera |
| 0 | Automatic show |
| 1, 2, 3 | Vertical shell with sphere, ring or narrow band |
| 4, 5, 6 | Carriers with companion, long glitter or comet |
| F or F11 | Toggle desktop fullscreen |
| Esc | Exit |

Use `--smoke` with the executable for your platform to check rendering and replay in a temporary window. See the [backend notes](docs/RENDERING.md#desktop-development-build) for requirements and test coverage.

### Linux release archive

With the Release build above, run

```sh
(cd ../desktop && cpack -G TGZ)
```

This produces a relocatable `OpenFireFlower-Linux-<architecture>.tar.gz` and SHA-256 checksum. Extract it anywhere and run `bin/openfireflower --fullscreen` or omit the flag for a window. The package uses the system SDL3 runtime. See [Linux dependencies and verification](docs/LINUX.md).

## Android arm64

See [Android build and device checks](docs/ANDROID.md) for the Gradle and NDK setup. The player requires Android 7.0 or later and OpenGL ES 3.0. Tap the sky for controls. Device testing is pending.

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

The shared implementation uses a C++17 core with a batched renderer, compiled to WebAssembly for the web and native code elsewhere. See [the plan](docs/TASKS.md) for the platform boundaries and dependency budget.

## Credit and provenance

All credit for the original FireFlower goes to **magna**. This is an unofficial preservation effort. No endorsement or affiliation is implied.

The specification draws on the supplied release documentation, technical analysis of the 1.70a executable and measurements from a separate experimental translation. The latter was useful for testing hypotheses. It has known differences from the Windows program and is excluded from the implementation inputs. We have not validated the entire specification against native playback. This is an independent implementation plan with a disclosed analysis history, not a claim of an entirely black-box study.

Keep the original executable, translated routines, resource data and extracted artwork out of this repository. Create new source and procedural artwork. The original distribution describes FireFlower as freeware. We claim no rights to license the original. The independently authored project code is available under the [MIT license](LICENSE). SDL retains its own zlib license.

If you are magna or have a public way to reach the author, we would love to hear from you through a [GitHub issue](https://github.com/birdie-github/OpenFireFlower/issues). Please keep private contact details private.
