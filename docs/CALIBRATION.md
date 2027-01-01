# Desktop and WebGL calibration

![WebGL automatic show at tick 300](show-2027-t300.png)

This capture is from the project's own WebGL renderer. The automatic show uses seed 2027 at Medium detail, 640 × 480, tick 300, camera time 5 s and reflections enabled. The image excludes browser controls.

## Paired measurements

[Raw results](calibration.csv) cover 54 frame pairs from the T08 revision. Both builds used the same fixed ticks, camera time (tick / 60), seed 2027, unity gain and native pixel dimensions. The desktop run used Linux, SDL 3.2.10 offscreen and Mesa 25.0.7 llvmpipe. The web run used Emscripten 4.0.20 and headless Chrome 151 with SwiftShader. The captures compare software renderers and exclude display color management.

| View | Pairs | Largest frame mean absolute channel error | Largest single channel difference | Largest RGB sum difference above 1,000 desktop units |
| --- | ---: | ---: | ---: | ---: |
| 640 × 480 | 18 | 0.0593 | 71 | 0.61% or less |
| 960 × 540 | 18 | 0.0394 | 46 | 0.43% or less |
| 540 × 960 | 18 | 0.0306 | 54 | 1.08% or less |

Channel values range from 0 to 255. The mean includes black sky, so it understates differences around small sparks. The sum is the total of all RGB codes in a frame. The relative comparison uses the desktop sum as denominator and excludes only the nearly dark tick 149. Clipped counts include pixels with any channel at 255. The largest isolated channel difference occurred in the 4:3 automatic show. Individual pixels are not interchangeable across drivers.

- **Exposure.** The largest clipped area was about 2.6% of the frame during the 4:3 shell flash. At tick 300 of the automatic show it was about 0.25% (752 desktop pixels and 753 web pixels). Keep unity gain for this baseline. The comparisons give no reason to boost the whole scene to compensate for faint trails.
- **Flash and reflections.** At 640 × 480 the desktop RGB sum rose from 92 at tick 149 to 15,895,492 at ignition. Isolating the lens pass by subtraction gave 10,917 units at tick 150, 181 at 168 and zero at 174, the end of the 24-tick flash. Both backends showed the same disappearance across all sizes. Low detail produced identical captures with the switch on and off.
- **Trails and glitter.** Scene 5 at tick 120 shows a continuous path below the lifting shell. Samples at 240, 243 and 246 show scattered bright and dim points along the expanding trails. The largest frame mean error was at tick 246 in 4:3. Motion, emission and glitter all contribute to changes between frames. The portrait view preserves the circular shape and leaves more sky vertically.
- **Ghost fit.** One extra instanced draw produces seven soft disks and three rings per eligible source. Radius scales with the shorter viewport dimension. The faintest rings use less than 1.5% of source RGB before depth attenuation. These gains are initial project choices. A source whose center leaves the frustum loses its reflections even while its halo overlaps the edge.

## Reproduce

Build both players as in the [README](../README.md). Keep native testing enabled. Use the browser smoke test dependencies plus NumPy and Pillow, all test-only. Run from the repository root with a desktop drawable of at least 960 × 960 or the SDL offscreen environment in [RENDERING.md](RENDERING.md).

```sh
cmake --build ../desktop --target capture_frames
python3 tests/calibrate.py ../desktop/capture_frames ../web-build --output ../frames > ../measurements.csv
```

The optional `--chrome` argument selects a Chromium executable. The script drives the built web module with exact steps, bypassing the interactive clock. It stores desktop readbacks in a temporary directory. Omit `--output` to skip saving PNG pairs. The filename fields are width, height, scene key, tick, Low flag, ghost flag and backend. The CSV columns follow the same order, then channel sums, clipped pixel counts, mean absolute error and peak channel difference.

## Native reference questions

No original Windows playback was measured in this run. The documented legacy flight can expire a tick later than the project's inclusive deadline. The exact ghost orientation, brightness, ring placement, flash exposure, glitter phase quantization and display transfer still need authorized native observations. Cross-backend agreement alone cannot settle those questions.
