# Desktop performance review

## Reproduce

From the repository root with SDL3 development files installed, use the
[desktop setup](../README.md) and leave BUILD_TESTING enabled.

```sh
cmake -S . -B ../profile -DCMAKE_BUILD_TYPE=Release -DOPENFIREFLOWER_DESKTOP=ON
cmake --build ../profile --target profile_player openfireflower
cmake --build ../profile
ctest --test-dir ../profile --output-on-failure
../profile/openfireflower --smoke
../profile/profile_player > ../show.csv
../profile/profile_player --sweep > ../sweep.csv
```

For this run both players used `SDL_VIDEO_DRIVER=offscreen EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1`.
Discard the driver banner before the line beginning with `case,`. Sample
process RSS once per second outside the player. Use nearest-rank percentiles
per frame, grouping sweep rows by case, viewport height and instance count.

## Scope

Engine fdc9f2d with the T13 profiling harness, GCC 14.2 Release, Debian 13,
AMD EPYC 9V74 virtual host, Mesa 25.0.7 llvmpipe LLVM 19.1.7, OpenGL 4.5.
No hardware GPU, display refresh, power mode or energy telemetry exposed.
The automatic show uses seed 2027, Medium, orbit camera, ghosts on, 1920×1080,
swap interval zero, ten seconds of warm-up and sixty seconds of wall time.
Ticks and dropped ticks are cumulative from startup. The camera follows the
simulation clock. Frames can repeat a tick or advance several ticks.

Frame time runs from simulation entry through swap. It excludes event pumping
and CSV output. Submission includes driver stalls. Swap includes a nonblocking
GL flush request because offscreen swap alone can leave work queued. The first
trial without explicit flush reached 2.34 GiB RSS and dropped 1,061 ticks by
the end of the run. Discard those timings. The flush is confined to the probe.
No GPU timer or forced completion was used. These CPU timings cannot establish
display latency or the integrated GPU target.

## Automatic show

7,414 frames from tick 600 through 4,197. Four simulation ticks dropped
(66.7 ms), zero skipped emissions. RSS samples after warm-up ranged from
99 to 103 MiB. 606 frames (8.2%) exceeded 16.67 ms.

| Metric | Median | p95 | p99 |
| --- | ---: | ---: | ---: |
| Frame ms | 6.018 | 19.914 | 32.626 |
| Simulation ms | 0.0004 | 0.457 | 3.991 |
| View preparation ms | 0.054 | 0.750 | 3.859 |
| Draw submission ms | 4.847 | 16.574 | 28.818 |
| Flush and swap ms | 0.288 | 4.864 | 8.769 |
| Live | 586 | 2,830 | 4,789 |
| Visible | 563 | 2,756 | 3,965 |
| Draw calls | 2 | 2 | 2 |

Uncapped rendering often runs between simulation ticks, explaining the tiny
median simulation cost. Percentiles are independent and cannot be summed.

## Fill and saturation

Synthetic view-space lights at fixed depth bypass simulation. Each case uses
ten settling frames and forty measured draws with ghosts off. The viewport
changes inside the same 1080p buffer, so the full-buffer clear stays constant.
Values include submission, flush and swap. Asynchronous work can cross frames.

| Fixture | Median ms | p95 ms |
| --- | ---: | ---: |
| 1,000 motes at 540p | 1.39 | 7.42 |
| 1,000 at 1080p | 2.55 | 11.69 |
| 10,000 at 540p | 9.08 | 16.77 |
| 10,000 at 1080p | 7.36 | 22.02 |
| 38,000 at 540p | 35.58 | 54.57 |
| 38,000 at 1080p | 42.78 | 95.60 |
| 38,000 coincident at 1080p | 45.89 | 154.85 |
| Eight coincident near heads at 1080p | 0.04 | 0.09 |
| Same heads with halos | 24.54 | 59.86 |

Count strongly affects submission. Reducing viewport area by 75% alone
still misses the frame budget at saturation. The reversed 10,000-light
medians illustrate the noise in short runs. Large overlapping halos are
particularly fill-sensitive. Preserve the layers and capacity policy pending
hardware measurements. No production optimization or quality change was made,
so there is no before/after fidelity claim. The simulation test separately
forces saturation, checks the population ceiling and verifies full drain.

## Browser and lifecycle

Use a Release web build, Playwright and
`python tests/web_smoke.py ../web-clean --chrome /path/to/chrome --profile`.
The probe wraps requestAnimationFrame before loading the player, discards
ten seconds and samples sixty seconds of callback start intervals and time
spent inside the callback. No readback. This includes browser scheduling
in the interval and excludes asynchronous completion from callback duration.

Headless Chrome 151.0.7922.34 with SwiftShader enabled, 1920×1080, same
seed and defaults, browser-controlled pacing. The renderer string was
unavailable. Across 625 callbacks, median/p95/p99 intervals were
60.2/314.8/457.8 ms and callback durations were 0.3/2.3/5.3 ms.
The large gaps occur outside the callback. This alone cannot attribute
them to compositing, rasterization or scheduling.

All six Release tests passed including the 28,000-recipe distribution check.
Desktop smoke verified replay, pause, resize and one draw for 38,000 instances.
The separate browser smoke run passed fullscreen, resize, pause, freeze,
context restoration and fallback. No draws occurred during the simulated
350 ms hidden interval. Desktop waits for events when hidden or paused.
These checks do not measure battery use. Integrated GPU timing, phone pacing,
thermal behavior and ten-minute platform soaks remain release checks.
