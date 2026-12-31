# FireFlower 1.70a behavior and simulation

Read this with [the effect recipes](EFFECTS.md), [rendering](RENDERING.md) and [validation](VALIDATION.md). Together these form the implementation specification. Start with a single rising shell in a fixed view. Establish its scale and timing before attempting the automatic show.

## Evidence and scope

- **Reference** means a mathematical or behavioral relationship inferred from analysis of the supplied 1.70a build. It is subject to correction by native observations.
- **Estimate** means an approximate property measured in an experimental translation. It is useful for calibration, not a frame-perfect oracle.
- **Design** means an independent choice for this project. Use it as the initial contract where the original's exact behavior is unknown, unsafe at a limit or dependent on display rate.

Reference executable SHA-256 for identifying the studied version only:

```text
39dacf1197a0412087a0a3570e6f759a954f12dc1578716e890a64b5c18611fa
```

No original files are needed to build, run or test this project. Do not reconstruct machine operations from these notes. Numerical resemblance in flight, timing and light is the goal. Binary compatibility, matching the original random sequence and reproducing driver artifacts are outside scope.

## World and clock

**Reference.** Use a right-handed 3D world. Y points up, X and Z span the launch plane. Distances are arbitrary world units, times are seconds, angles are radians. The ground at y = 0 is a launch reference. There is no visible floor or collision response. Explosions stay in world space when the camera moves.

**Design.** Simulate at h = 1/60 s with a monotonic accumulator. The original advances by measured elapsed time. A fixed step gives one reproducible interpretation of its motion. Carry fractional time across frames. Run at most six steps per presentation and discard excess wall time with a diagnostic counter. Never pass a long suspend interval into physics. Freeze all clocks while paused or inactive and rebase on resume. In offline tests advance exact tick counts without dropping steps. At high refresh rates interpolate surviving positions between ticks, preserving particle identity across removal. Show newborns at their own positions.

Use a documented, seeded generator. Define U(a,b) as a uniform real between the endpoints, upper end excluded, with U(a,a) = a. Use independent draws unless a property is shared explicitly. Prefer separate streams for show scheduling, shell construction and particle variation. A dropped spark, resize or disabled halo must not change subsequent launch choices. Record seed, configuration, tick and generator version for replay.

## Show timing

**Reference.** Three independent rhythms interact. A selector favors particular families for an interval. A slower wave modulates launch frequency. A separate orbit changes the view. Avoid synchronizing them.

- Start in selector 6. After 10 s choose uniformly among 0 through 6, including repeats. Hold each subsequent choice for U(15,25) s. Reroll individual shells within the family.
- At startup choose an independent phase φ = U(0,2π) once. Let t be elapsed show time. The threshold for the next launch is T(t) = (20 + 10 sin(φ + 0.1 t)) / D. Include φ in replay state. A fixed zero phase is useful for fixtures only. Recompute each tick. The period is about 62.83 s.
- Accumulate launch credit from zero at 1 unit/s, or 0.3 unit/s when the most recent shell requests a slow interval. When credit strictly exceeds the current T, launch one shell and clear the credit. The slower rate gives long glitter time to clear. The show clock itself always runs at normal speed.
- A selector change affects future launches only. A manual trigger in the test harness can bypass the wait.

| Detail | D | Nominal interval range | Density d | Relative linear sprite scale |
| --- | ---: | ---: | ---: | ---: |
| Low | 10 | 1–3 s | 2 | 1 |
| Medium (original default) | 10 | 1–3 s | 3 | 1 |
| High | 20 | 0.5–1.5 s | 3 | 1 |
| Maximum | 20 | 0.5–1.5 s | 6 | 0.8 |

High changes the frequency relative to Medium even though the per-shell density setting is identical. Avoid scaling both twice. The density d also controls the spacing of trail births. See [counts and variants](EFFECTS.md) for the non-linear response at Maximum.

## Shell flight

**Reference.** Launch independently from (U(−8,8), 0, U(−3,3)) with velocity (U(−5,5), U(10,20), U(−5,5)). For the normal bursting shell, start white and shift toward the primary burst color. A very rare nonbursting comet has a separate flight profile in [the recipes](EFFECTS.md). Gravity magnitude is 1. The fuse is 2.5 s. Detonate at the fuse deadline even if the shell is still climbing. Do not force the apex to coincide with ignition.

Ordinary stars use gravity 0.5. An ordinary burst begins at the parent's position. Its initial velocity is a new vector sampled around the parent's velocity axis. Do not add the parent's full translational velocity. See [directions](EFFECTS.md). Short ember clouds follow the same principle. Small detached trail particles have their own drift.

## Motion and lifetime

**Reference.** For a step of duration h, position p, velocity v, upward unit vector Y, gravity magnitude g and optional constant extra acceleration a, the flight rule is

```math
p' = p + h v, \qquad
v' = (1-kh)(v-ghY)+h a.
```

The order matters. Move with the old velocity, then damp the gravity-adjusted velocity. Ordinary drag k = 0.9 per second. Trail motes use k = 0 and g = 0. For the accelerated variant choose a fixed isotropic vector of magnitude 5 at birth. Redrawing it each tick would cause a random walk. Otherwise a is zero.

**Design.** Age by h using integer tick deadlines where possible. For a lifetime L expire at the first tick with age ≥ L (compute the tick deadline once, avoiding repeated floating-point addition). Use a small positive minimum of one tick for sampled lifetimes. The legacy update can visit newly created particles in the same pass. Its launch decision follows simulation and drawing. The tick rules below deliberately make birth and expiry independent of storage order. Treat an event within a tick as occurring at its end for ordinary bursts. Keep a previous position for trail placement.

At each tick:

1. Advance the clocks and decide which shells will launch.
2. Move the particles alive at tick start. Emit any trail points due through the end of their active interval.
3. At expiration of a bursting parent schedule all burst groups once at the final position. Expiring particles disappear. Ordinary trail motes never burst. Handle the rare comet spray as a separate emission event.
4. Admit new shells, stars, burst flashes, warm embers and trail points under the capacity policy. Newborns begin at age zero and first advance next tick. No recursive same-tick advancement.
5. Calculate appearance from the resulting state. Rendering must not consume simulation randomness.

This defines a stable boundary for simultaneous deaths and births. Do not depend on the iteration order of a container to give one child an additional tick.

## Persistent trails

**Reference.** A trail is a sequence of separately living points. It can coexist with a luminous moving head. A streak drawn behind a fast particle alone cannot reproduce the trails left by repeated emissions.

- First launch-trail event at age 0.02 s. First event for a burst star after U(0.1,1.1) s. Subsequent spacing comes from the family and density d. Retain the first delay even when it differs from the spacing. Each emitter has its own phase.
- Account for every elapsed interval. For example, 0.010 s until the next event, spacing 0.020 s and 0.055 s elapsed produce three events and leave 0.015 s until the next.
- The reference scatters births along the recent flight segment. **Design** — place them at their fractional event times on the segment with optional bounded jitter. For the example use fractions 10/55, 30/55 and 50/55 before jitter. No stacked clumps at low refresh rates.
- Give each mote an isotropic drift with speed U(0,S). This is uniform in radius, not in volume. Multiply its nominal lifetime by 1 − 0.8u, where u is the emitter's fractional age at emission. Late deposits die sooner. Give each a size multiplier U(0.5,1.5).
- **Design** — use positive intervals only. A disabled emitter has no deadline. Consume skipped events arithmetically at capacity. Never let an overdue emitter build a backlog.

## Color and extinction

**Reference.** Let u = clamp(age/L, 0, 1). First interpolate RGB from birth color A to destination B. Multiply the result by an envelope.

```math
C(u) = ((1-u) A + u B) E(u)
```

| Envelope | E(u) | Effect |
| --- | --- | --- |
| Ordinary | min(1, 3(1−u)) | Holds brightness until the final third |
| Delayed pulse | sin(πu²) | Dark at ignition, peaks around u = 0.707, extinguishes at death |

For glitter, further multiply by approximately (1 + sin(phase + 31.4 age))/2. The reference advances phase between adjacent particle slots by about 0.7 rad and uses a quantized sine. Likewise the pulse approximates sin(πu²) with a downward-rounded argument in 0.01 rad steps. This is about five cycles per second. **Design** — give siblings distinct stable phases over 0 to 2π. Avoid lockstep blinking and per-frame random noise. Use independent new phases for glittering star motes. Launch motes stay steady. Apply display gain separately from the lifetime calculation.

## Capacity and performance

The reference ceiling is 38,000 live particles. **Design** — use that default and allow smaller limits for tests. Reserve room for rising shells and burst carriers. Preserve one flash per burst where practical. Give primary and secondary stars priority over extra embers and trail deposits. At saturation select a representative angular subset rather than cutting a ring into a wedge. Drop excess events permanently, count them and release dead entries before admitting new ones.

Keep immutable per-shell parameters valid until the last descendant dies, even across selector changes. Bound pending events as well as live storage. Aim for work proportional to active particles plus admitted births, with no per-particle heap allocation in steady state. No GPU readback is necessary for simulation. Test adjacent expirations, zero speed, a nearly vertical axis, tiny capacity and several overlapping generations.
