# Validation and calibration

Validate the [simulation](SPECIFICATION.md), [shell choices](EFFECTS.md) and [renderer](RENDERING.md) separately. These are tests to implement. No native performance or visual parity is claimed yet.

## Numerical fixtures

Use double precision for test expectations. Allow 0.0001 absolute error for the short trajectories below when running with floats. Run fixed tick counts, with automatic launching off and no random draws unless specified.

| Fixture | Expected result |
| --- | --- |
| Shell from origin, velocity (0,15,0), g = 1, k = 0.9, h = 1/60 | Tick 1 gives y = 0.25, vertical speed 14.758583 |
| Same shell after 60 steps | y = 9.567106, vertical speed 5.404605 |
| Tick 150 on the same flight | Detonation at y = 13.293636 with upward speed 0.573227. Sample before removal. Exactly one event |
| Undamped mote from (1,2,3), velocity (0.2,0,−0.1), lifetime 2 | After 60 ticks at 60 Hz position is (1.2,2,2.9) |
| White to (0.7,0.4,0), ordinary at u = 0.5 and 0.9 | (0.85,0.70,0.50) and (0.219,0.138,0.030) before display gain |
| Pulse at u = 0, 0.5, 1/√2, 1 | Envelope 0, 0.707107, 1, 0 |
| Base mote life 2, emitter halfway through life | Mote life 1.2 s |
| Trail with 0.010 s left, 0.020 s period, advance by 0.055 s | Three births, 0.015 s remaining |
| Launch thresholds at t = 0, 5π, 15π with D = 10 and phase φ = 0 | 2, 3, 1. At D = 20 each is halved |
| Initial phase φ = π/2, D = 20, t = 0 | Threshold 1.5. No launch at exactly 1.5 units of credit |
| Close-spaced trail, Maximum | Launch spacing 1/300 s, star spacing 1/75 s. First launch deposit still waits 0.02 s |
| Close-spaced carriers, Medium | Bounds 1 and 2. A fractional draw of 0.9 produces one primary carrier |
| Burst with 12 primary and 7 companion stars | Before culling, 12 warm embers and one flash in addition to the 19 stars. No duplicate flash for the companion |
| Carrier expiring with zero children | One carrier flash and no warm embers. Terminal stars expiring nearby add neither |
| Shell flash at age 0.30 s | Fractional age 0.75, radius multiplier 0.5 relative to q for size 49, color multiplier 0.1875 before angular gain |
| Shell with projected speed 5, age 0.5, life 2, no trails | M = 15.85. For q = 0.12857 × 0.707 the rear reach is about 1.441 world units |
| Two identical velocity projections with v·F = −3 and +3 | Highlight factors 1.5 and 0 respectively. Same streak length and same absolute-angle boost |
| Eye at t = 0, 4:3 projection | Aim point at image center. A view point (4,3,10) maps to the upper right boundary |
| RGB overlap on normalized target | Adding (0.8,0.1,0.3) and (0.5,0.4,0.1) gives (1,0.5,0.4) within quantization |

**Deadline distinction.** A diagnostic flight in the experimental translation gave y = 9.567110 after 60 ticks and y = 13.293639 after 150. The shell was still present at tick 150. The legacy age comparison and accumulated floating-point time can defer expiry to the following tick. The new engine deliberately uses an inclusive tick deadline. Test the state immediately before dispatch separately from the event count.

Verify the conditional sampler separately from visual tests. Before overrides the mixed branch gives P(trails) = (1 − 0.6 × 0.1) × 0.33 = 0.3102 and P(slow) = 0.09306. After the override, selector 4 has P(slow) ≈ 0.95465. Check probability boundaries with injected draws. Test the clipped band with α = π/3 and width 5π/6, which must end at π. Exercise the rare comet by forcing it, never by waiting for a lucky seed.

Exercise 10,000 unit directions about each coordinate axis, a diagonal and the degenerate fallback. Check every norm and band bound within 0.00001. For a full sphere test mean axial component near 0 and second moment near 1/3, each within 0.025 for a fixed representative seed. For a ring every axial component is near zero. Verify that a zero-width non-equatorial band still has azimuthal spread.

Test birth at capacity, consecutive simultaneous deaths, children surviving a family change, no more than two burst generations after launch, disabled emitters and eventual drain to zero with launching disabled. Hold zero, tiny and normal budgets. No NaNs, orphaned references, negative counts or retry storms. Verify matching launch logs under 30, 60 and 144 Hz presentation schedules covering equal simulated time with no dropped time.

## Cross-checks during specification review

The launch wave, selector probabilities, interval divisors, color modulation and optical passes were traced in the 1.70a build identified in [the specification](SPECIFICATION.md). As a secondary check, 20,000 generated descriptions from the experimental translation cycled through the seven selectors and three density values. All 19,997 normal descriptions matched the primary count bounds, including the extra density increase on non-carrier Maximum shells. The three exceptions were the special comet branch. This is a consistency check between two readings of the same program. It does not establish the true visual frequency of each effect in a timed show. Long glitter deliberately reduces launch frequency.

In an isolated head geometry probe with size gain 0.12857, projected speed 5 and the parameters above, the translated projection gave a rear extent near 1.4408. Opposing axial velocities changed the sign of the submitted highlight while keeping the elongated layers equally bright. Validate the signed result after color clamping and check that the flash's soft mask cannot leak into the next normal spark.

## Reproducible scenes

Provide a headless or test-only way to select the following conditions. Save seed, detail, tick, viewport, camera time, family, feature overrides and engine revision with results. Prefer numerical checks and images generated by the new implementation. Do not require a network connection or legacy binary.

| Scene | What to inspect |
| --- | --- |
| One vertical shell at 60 Hz | Compare ticks 60, 149, 150, 180, 240 and 330. Inspect the lag between flash and bloom |
| Single ring with fixed axis | Orbit from face-on to edge-on. Shape narrows continuously and preserves its center |
| Sphere and narrow band | No polar clumps or unintended flat disk. Freeze camera and inspect depth |
| Forced carrier family | Several distinct ignition centers. Children emerge where carriers die |
| Long glitter with trails | Motes remain in world space. Pause and move the test camera to expose screen-space artifacts |
| All selectors and details | Generate 1,000 shells per pair. Compare distributions, correlations and outliers. Investigate differences over ten percentage points from the estimates before tuning |
| Forced rare comet | Check dispersed secondary sprays along the path and a quiet expiry. No zero-lifetime divisions |
| Optical layers | Isolate the moving halo, contracting flash and lens ghosts. Compare a center crossing, an off-screen source and Low detail |
| Saturation | Force 38,000 visible motes, then a mixed burst and a full drain. Also test near-camera halos and heavy overlap separately |

For native comparisons use authorized playback observations if available. Compare intervals, trajectories, ring aspect, peak radius, fade duration, bright area, white clipping and density over multiple samples. Align by burst time and viewport. Do not demand pixel equivalence between unrelated random streams. Keep native observations distinct from estimates in these documents. Record disagreements and improve the smallest relevant equation. No reference material needs to ship.

## Performance protocol

See the [desktop performance review](PERFORMANCE.md) for the profiling commands, software-rendering results and remaining hardware checks.

Run optimized builds. Note CPU, GPU, driver, OS, browser, power mode, resolution, refresh cap, seed and detail. Warm up for 10 s. Measure at least 60 s of the same replay and report median, p95 and p99 frame times, live and visible counts, emissions skipped, dropped simulation time, draw calls and steady-state memory. Separate simulation, CPU submission and presentation wait. Collect GPU timing only when supported without forced synchronization.

Aim for 60 Hz at 1080p on a named modern integrated GPU. This is a target, not a measured result. At a fixed count vary resolution to isolate pixel cost. At fixed resolution vary count and toggle halos to identify the bottleneck. Compare desktop, phone and browser results separately. Check thermal behavior on Android and verify near-idle work while hidden. Include a ten-minute soak, resize, fullscreen transitions, pause, background and graphics context recovery before release.
