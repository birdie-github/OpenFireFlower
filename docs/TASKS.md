# Roadmap and acceptance criteria

**Status** — T01–T09 complete. T10–T12 build preparation is complete. Platform verification is outstanding. T13 desktop and browser results are recorded. Desktop CI is configured. Native checks remain open. Work in order unless a task explicitly allows another prerequisite. Check a task only when its acceptance criteria are satisfied. Add evidence beside it. See [AGENTS.md](../AGENTS.md).

## Proposed architecture

Use a C++17 core, CMake and a small shared GPU rendering layer. Use desktop OpenGL 3.3 core (4.1 core on macOS), OpenGL ES 3.0 on Android and WebGL 2 through Emscripten for the browser. Use SDL3 for desktop windows, input and lifecycle. Use the browser's canvas, animation callback and a thin HTML/JS host. Avoid shipping a browser runtime, scripting engine, image decoder, external asset pack or GUI toolkit. Keep the dependency decision reversible until the platform check.

| Proposed path | Add when needed |
| --- | --- |
| `src/core/` | Simulation, shell recipes, deterministic show and math |
| `src/render/` | View, instances, shaders, procedural light and resource lifetime |
| `src/app/` | Shared playback and controls |
| `platform/desktop/` | Linux, Windows and macOS startup and event loop |
| `platform/web/` | Static page, browser input and WebAssembly integration |
| `platform/android/` | Android project, lifecycle and packaging |
| `tests/` | Headless fixtures, repeatable scenes and performance tools |
| `docs/` | Specifications, build notes and measurements |

Create only directories needed for current work. Do not make desktop development require the Android SDK, Emscripten or a graphics dependency for headless tests. Keep build products outside the source tree.

## Shared simulation

- [x] **T01 — One shell.** Create the minimal CMake core and CTest executable, with no external dependencies. Implement fixed-tick flight, age and exactly one detonation event carrying position and velocity. Pass the [one-shell numerical tests](VALIDATION.md) through tick 150 and verify no second event. Document configure, build and test commands. No renderer yet.

  Evidence (Linux, GCC 14.2) — `cmake -S . -B ../build`, `cmake --build ../build` and `ctest --test-dir ../build --output-on-failure` passed. Checked ticks 1, 60 and 150, lateral motion and no repeat through tick 300. Also passed with `-Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined` and `ASAN_OPTIONS=detect_leaks=0` because tracing blocked LeakSanitizer. Numerical fixtures only.
- [x] **T02 — One burst.** Add an explicit seed and replayable sampler, sphere, ring and angular band about any axis. Connect the T01 event to one terminal group. Test distribution, zero velocity, color curves and full drain.

  Evidence (Linux, GCC 14.2) — `cmake --build ../build` and `ctest --test-dir ../build --output-on-failure` passed both tests, also under ASan/UBSan with leak detection disabled as in T01. Checked 10,000 directions per shape and axis, seeded replay, color fixtures and a 200-star ring through expiry. Headless only.
- [x] **T03 — Generations and trails.** Add carriers, companions, short ember clouds, distinct burst flashes, staggered child fuses and persistent motes. Cover within-tick event spacing, drift, aging and simultaneous birth/death. Exercise tiny capacity and a 38,000-particle load without unbounded pending events.

  Evidence (Linux, GCC 14.2) — `cmake --build ../build -j4` and `ctest --test-dir ../build --output-on-failure` passed all three tests, also with T01 warning and sanitizer flags and leak detection disabled. Verified staggered and simultaneous deaths, zero-child flashes, fractional deposits, drift, aging and drain at capacities 0, 3 and 38,000. The stress fixture forces 150 children per carrier and drops over five million births without queuing retries. Headless tests only, no frame-rate claim.
- [x] **T04 — Automatic show.** Implement the [family recipes](EFFECTS.md), randomized launch phase, conditional selector overrides, forced rare comet, selector epochs, four detail settings and seed replay. Produce a headless statistics report. Check selector distributions and verify independence from presentation and dropped optional particles.

  Evidence (Linux, GCC 14.2) — `cmake --build ../release -j4` and `ctest --test-dir ../release --output-on-failure` passed all five tests, also with T01 sanitizer flags and leak detection disabled. [28,000 recipes](SHOW_STATS.md) sampled by `../release/show_stats`. Checked conditional boundaries, forced comet, ten minutes of scheduler ticks and matching 40-second launch logs at 30/60/144 Hz with capacities 8/38,000/0. Headless only.

## First picture and web demo

- [x] **T05 — Camera and rendering inputs.** Implement the [view and footprint math](RENDERING.md), frustum handling, independent procedural masks and compact draw inputs. Test projection, view-parallel velocity, signed highlights, tail direction, flash contraction, color saturation and portrait framing without a display.

  Evidence (Linux, GCC 14.2) — `cmake --build ../release -j4` and `ctest --test-dir ../release --output-on-failure` passed all six tests, also under ASan/UBSan with leak detection disabled. Checked orbit, portrait and wide framing, clipping including offscreen tails and halos, layer geometry, signed highlights, flash contraction, mask isolation and additive saturation. CPU math only. GPU output and native appearance remain unverified.
- [x] **T06 — First interactive build.** Verify the context and extension requirements of the proposed backends. Record the smallest viable native dependency and GL function-loading strategy. Render the T01–T05 scenes in one desktop development window using instanced additive layers. Confirm draw calls stay bounded as particle count grows. Include resize, close, camera hold, pause and deterministic replay.

  Evidence — [Desktop build](../README.md#run-the-desktop-player), `ctest --test-dir ../desktop --output-on-failure` and `../desktop/openfireflower --smoke` passed in Release and ASan/UBSan builds with leak detection disabled. Seven scenes replayed identically. One draw through 38,000 instances. [SDL3 offscreen and Mesa checks](RENDERING.md#desktop-development-build) only. Visible desktop, hardware and browser testing remain open.
- [x] **T07 — Browser demo.** Build the same core and renderer with Emscripten for WebGL 2. Produce a static, self-contained directory with relative assets suitable for a GitHub Pages project subpath. Document local HTTP serving. Verify motion in a real browser, high-DPI resize, touch and keyboard controls, user-initiated fullscreen, background suspension, context restoration and a clear unsupported-device message. No CDN or server-side logic. Publish only when authorized.

  Evidence — [Web build](../README.md#run-the-browser-demo) and `python3 tests/web_smoke.py ../web-build` with a Chrome 151 headless shell supplied via `--chrome` passed on SwiftShader. Verified the project subpath, motion, 2× resize, keyboard, emulated touch, fullscreen, lifecycle freeze/resume, synthetic visibility changes, WebGL restoration and fallback. Native CTest and desktop smoke passed. Physical mobile devices and actual tab switching remain untested. Unpublished.
- [x] **T08 — Calibrate the picture.** Compare seeded desktop and browser scenes across 4:3, widescreen and portrait. Implement and isolate the lens ghost pass. Check exposure, flash timing, trails and glitter, including the Low detail suppression of ghosts. Record novel render captures and measurements where appropriate. Track unresolved differences from native reference observations separately. Update the README with verified demo instructions.

  Evidence — [54 paired captures and reproduction commands](CALIBRATION.md) from SDL offscreen and Chrome 151. Verified Medium ghost isolation, Low suppression and flash cutoff across three aspect ratios. Native CTest, desktop and browser smoke tests passed. Hardware display and original Windows playback comparisons remain open.

## Native applications

These tasks can proceed independently after T06. Deliver ordinary standalone applications first. OS screensaver registration, store distribution, live wallpaper and installers are separate decisions.

- [x] **T09 — Linux.** Produce a release build with a documented dependency list and relocatable bundle or package. Test windowed and fullscreen on X11 and Wayland where available, including focus changes, display scaling and clean exit. Record remaining gaps and inspect dynamic dependencies.

  Evidence — [Linux Release archive](LINUX.md) built with GCC 14.2 and `cpack -G TGZ`. Verified SHA-256, relocation, `readelf -d` (no RPATH/RUNPATH) and `ldd` with system runtime dependencies available. Extracted binary passed `--smoke` on Xvfb/JWM with Mesa llvmpipe at 96 and 144 DPI (1× and 1.5×). Tested fullscreen startup, F/F11, window size restoration, focus changes, minimize/restore and clean Alt+F4 and Esc exits. Six CTests passed in Release and ASan/UBSan builds with leak detection disabled. Wayland unavailable (no compositor and Unix sockets blocked). Physical GPU and mixed-monitor scaling untested.
- [ ] **T10 — Windows.** Build an x64 release and portable ZIP. Check the runtime DLL set on a clean system, DPI changes, graphics initialization errors, fullscreen and exit without installation.

  - [x] [Build preparation](WINDOWS.md) — CMake generated Windows x64 Release rules with static SDL 3.2.10, GUI entry point and ZIP staging. Clang 19 targeting x86_64-windows-gnu passed syntax checks for all 15 C++ files. Fixed the missing return in the SDL capture entry point.
  - [ ] Native MSVC link, package and clean-system checks. No binaries or archives requested for this pass.

- [ ] **T11 — macOS.** Build an application bundle and verify the selected graphics context and shader version on macOS. Exercise Retina backing size, native fullscreen, suspend and quit. Document tested architectures and signing or notarization status. Keep distribution credentials outside the repository.

  - [x] [Build preparation](MACOS.md) — CMake generated Release rules for arm64 and x86_64 with static SDL 3.2.10. Checked the generated plist, executable name and link inputs. Clang 19 passed syntax checks for all 15 C++ files on both targets.
  - [ ] Native Apple SDK link, bundle and runtime checks. No signing or notarization performed.

- [ ] **T12 — Android.** Use the NDK with a minimal Gradle host. Produce an installable test APK for arm64. Verify touch controls, rotation, surface recreation, pause/resume, back navigation and sustained frame pacing on a device or emulator. Record which was used. No unnecessary permissions. Keep signing keys private.
  - [x] [Android host and build preparation](ANDROID.md) — Gradle 8.10.2 passed `compileDebugJavaWithJavac externalNativeBuildDebug`. NDK r28c and CMake 3.22.1 linked arm64-v8a for API 24 with warnings as errors. JDK 17 compiled the activity against API 35. A Linux Mesa probe drew 360 frames across three ES contexts with one native session.
  - [ ] APK and device checks deferred. No APK generated and no Android device or emulator used.

## Release readiness

- [ ] **T13 — Performance review.** Run the [validation protocol](VALIDATION.md). Profile simulation, submission and fill separately. Compare before and after any optimization, including memory, battery-sensitive behavior and fidelity at saturation.
  - [x] [Desktop and browser baselines](PERFORMANCE.md) — Release CTest, SDL smoke, 10 s warm-up and 60 s replay plus controlled count, viewport, overlap and halo tests. Chrome 151 logged 625 callbacks over 60 s. No playback optimization applied.
  - [ ] Hardware-accelerated graphics and phone performance, Android thermal behavior and ten-minute platform soaks remain unverified.
- [ ] **T14 — Automation and release.** Add or consolidate target-specific CI builds and headless tests. Verify artifacts from clean checkouts and document optional SDKs, download sizes, runtime dependencies, licenses and checksums. Confirm the license for independently authored code with the maintainer before release. Link only tested builds and authorized deployments.
  - [x] [Desktop workflow and verification](CI.md) — Windows x64, Ubuntu 22.04 x64 and universal macOS only. MIT confirmed for independent code. actionlint 1.7.7 passed. A clean Debian 13 offscreen-only static SDL build passed all six tests, package extraction, license and executable comparisons, SHA-256 and Mesa smoke. See each Actions summary for actual archive sizes and hashes.
  - [ ] Confirm all three hosted jobs and downloaded artifacts before announcing builds.
