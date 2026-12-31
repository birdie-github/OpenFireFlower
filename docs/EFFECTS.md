# Composing the fireworks

Use [the simulation rules](SPECIFICATION.md) for units, clocks, motion, color and evidence labels. The names here describe motion. They are project terminology. Treat the numbers as starting points for matching a distribution of shows. The selectors bias the show rather than picking seven individual shapes.

## Anatomy of a shell

A normal **shell** rises for 2.5 s. Its death produces a primary group, an optional companion group at the same origin, a short warm cloud and one contracting flash. The rare comet below has no detonation. A **star** is a luminous moving point. A **carrier** is a star that bursts again. Its children start where it expires, so their centers spread through space and ignite at different times. **Motes** are the small moving points left along a trail. Ordinary motes neither spawn children nor emit trails. The rare comet uses a special spray source instead.

Choose a whole shell recipe at launch. Share its speed bounds, color pair, angular bounds and timing ranges within each group. Sample individual directions, speeds and lifetimes within those bounds. This correlation gives a recognizable shape even when thousands of particles overlap. Randomizing every attribute for every point destroys it.

## Family calibration

**Estimates.** In a diagnostic sample of 500 generated shell descriptions per selector at density 3, the following fractions had each property. A property is counted once per shell. Columns overlap. Measurements come from an experimental translation without rendering, not from a Windows capture. The last two selectors share a selection path. The differences between those rows illustrate sampling noise.

| Selector | Character | Shell trails | Primary bursts again | Companion | Primary glitter | Slow interval |
| ---: | --- | ---: | ---: | ---: | ---: | ---: |
| 0 | Delayed bloom | 2% | 2% | 60% | 7% | 1% |
| 1 | Scattered secondary flowers | 2% | 97% | 60% | 9% | 1% |
| 2 | Streaming stars | 96% | 2% | 62% | 11% | 1% |
| 3 | Streaming carriers | 96% | 96% | 66% | 9% | 0% |
| 4 | Long glittering fall | 97% | 18% | 37% | 96% | 96% |
| 5 | Mixed | 29% | 40% | 81% | 17% | 9% |
| 6 | Mixed | 29% | 39% | 80% | 21% | 10% |

**Reference.** Use the following conditional probabilities for ordinary random playback. The measured percentages above are a cross-check. They include the override below, so do not apply them a second time. Percentages ignore random number quantization.

| Selector | Primary carriers | Companion | Trails | Special behavior |
| --- | ---: | ---: | --- | --- |
| 0 | Never | 60% | Off | Dense 10%, pulse enabled |
| 1 | Always | 60% | Off | Pulse enabled 50% |
| 2 | Never | 60% | On | Standard streaming mixture |
| 3 | Always | 60% | On | Standard streaming mixture |
| 4 | 20% | 40% | On | Long glitter, slow interval |
| 5 or 6 | 40% | 80% | Conditional | Mixed rules below |

- With probability 5% per launch, replace the entire selection with a fresh mixed draw. The override is allowed even for selectors 5 and 6. Apply at most once.
- In a mixed draw, choose carriers and companion independently. Only non-carrier displays can go dense, with probability 10% conditional on having no carriers. Dense displays never trail. Otherwise enable trails with probability 33%. Given trails, select long glitter with probability 30%. Of the remaining streaming displays, 30% are accelerated. Split the rest equally between standard and close-spaced. If trails are off, enable pulse with probability 70%.
- For selectors 2 and 3 without override, acceleration probability is 20%. Split the rest equally between standard and close-spaced. For every selector, long glitter alone sets the slow interval. Otherwise choose glitter with probability 10%, independently of acceleration. Share glitter with all burst groups and their trail motes, but keep the lifting shell and its own motes steady.
- The pulse switch applies to direct primary stars only when they are not carriers. Carriers use ordinary extinction. A companion receives the switch directly. A second generation receives it with a further independent 50% chance **per group** when enabled. Thus a standard selector 0 companion pulses every time and selector 1 children pulse in about 25% of groups before overrides.

**Rare comet.** Within the 5% override only, a trailing, non-long-glitter mixed draw has a further 2% chance to become a single nonbursting comet. This works out to roughly one in 4,600 launches (0.05 × 0.94 × 0.33 × 0.70 × 0.02). Give it a forced test scene. Launch from independent X and Z in [−10,10] at ground level with horizontal components U(−15,15), vertical U(10,30), gravity 6, ordinary drag and 2.5 s life. Start at the selected primary color and cool toward its destination. The comet itself expires quietly. Its trail produces a chain of tiny bursts instead of a final explosion.

**Design interpretation of the rare branch.** The reference assigns a zero effective life to the intermediate trail source. Resolve that source as a one-shot emission event, avoiding division by zero. After the initial 0.02 s delay, at intervals of 0.06/d choose an isotropic drift direction for the source. The reference drift speed limit is U(0.1,1.5). Use the sampled direction as the spray axis. Create floor(U(0,9d)) tiny stars and the same number of warm embers. Do not add a large flash. Use a shared lifetime U(0.2,1.5), size factor 0.8, zero gravity, ordinary drag, and a speed drawn between zero and a shared upper bound U(0.5,1.5) before the 1.9 multiplier. Use a random band with lower angle U(0,π/2) and added width U(0,π/2). Cool from a separate random RGB toward amber. These children are terminal. Never propagate stale values from a previous shell.

### Counts and variants

**Reference.** The table gives lower and upper parameters for primary counts. Use d from [the detail table](SPECIFICATION.md). A direct group has weight W = 1, a carrier group W = 0. Add 5 for dense and 1 for a non-carrier group at Maximum. Let J be 1 without trails, 3 with trails or 9 for close-spaced trails. Then

- Lower = 1 + floor((100 W + 2) d / (2 J)).
- Upper = floor((100 (W + δ) + 15) d / (2 J)), where δ = 1 for a direct group and 0 for carriers.
- The original primary count draw interpolates between these bounds with a 15-bit fraction and truncates. The upper bound is reached only at the top endpoint unless the bounds coincide. **Design** — use floor(U(lower,upper)) with the equal-bound convention. In particular 1–2 almost always means one carrier, not a fair coin.

These numbers follow from the density rule. Values describe the initial group alone. For example, a Maximum streaming star group has W = 2 and J = 3, giving bounds 203 and 315. Motes can dominate the live population.

| Primary group | Low | Medium / High | Maximum |
| --- | ---: | ---: | ---: |
| Direct bloom | 103–215 | 154–322 | 607–945 |
| Dense bloom | 603–715 | 904–1,072 | 2,107–2,445 |
| Carriers without trails | 3–15 | 4–22 | 7–45 |
| Streaming stars | 35–71 | 52–107 | 203–315 |
| Close-spaced trails | 12–23 | 18–35 | 68–105 |
| Streaming carriers | 1–5 | 2–7 | 3–15 |
| Carriers with close-spaced trails | 1 | 1–2 | 1–5 |

**Reference and design.** If the companion is enabled, halve an independent integer draw from the same span, round down and add an independent uniform integer from 0 through 49. The companion is a terminal group even when the primary group consists of carriers. Give it its own hue and shape. For each carrier choose a fresh child count from zero up to roughly 25 times the density setting without trails, or floor(25d/3) with trails. Close spacing does not divide this child count again. At density 3 these upper bounds are 75 and 25. Use half-open ranges for child draws. Stop after this generation.

### Recipes

1. **Selector 0.** Direct bloom. Use the density draw above. Primary lifetime U(2,2.5), delayed pulse. Companion U(1,2.5), with the shared pulse rule above. A colored flash and warm embers precede the delayed shell becoming fully visible.
2. **Selector 1.** Carriers without trails. Draw a shared lower fuse bound U(0,1.6) and give each carrier a lifetime from that lower bound to 2 s. Give carriers a halo. Each releases a group with lifetime U(1,2.5). Use the conditional pulse rule above. The companion ignites at the original center.
3. **Selector 2.** Both launch and burst leave trails. Use the standard, close-spaced or accelerated variant below. Most heads retain the ordinary envelope. Leave room between leading points and cooling trails.
4. **Selector 3.** Use the carrier fuse rule from selector 1 and the streaming carrier count. Both carriers and their children emit trails. Use the variant's terminal lifetime for the children, as for a companion. This produces small sprays scattered along expanding paths.
5. **Selector 4.** Slow glitter. Before overrides, one in five uses streaming carriers with the normal carrier fuse and long-lived children. All other shells use the streaming star count. Use weak lateral drift for the motes. The longest streamers fall substantially before extinction.

**Reference timing.** Choose the variant once per shell as specified above. All values are seconds. The spacing columns are for d = 3. Multiply both spacings by 3/d, leaving lifetimes and initial delays unchanged. Equivalently the launch and star spacings are 0.06/(d f) and 0.24/(d f), with f = 3 for close-spaced, 2 for accelerated and 1 otherwise. Carrier fuse bounds override the direct primary life column. Draw a base mote lifetime once per emitting group, then shorten each mote's life by the emitting parent's age fraction. Sample terminal star lifetimes independently. Use a positive floor of one tick.

| Variant | Launch spacing | Star spacing | Direct primary life | Companion / child life | Launch mote base life | Star mote base life |
| --- | ---: | ---: | --- | --- | ---: | --- |
| Standard | 0.020 | 0.080 | 2–2.5 | 1–2.5 | 1.40 | 0.5–2 |
| Close-spaced | 0.020/3 | 0.080/3 | 3–3.5 | 2–3.5 | 1.65 | 1.5–3 |
| Accelerated | 0.010 | 0.040 | 1–1.5 | 0–1.5 | 1.40 | 0.5–2 |
| Long glitter | 0.020 | 0.080 | 5–5.5 | 4–5.5 | 2.15 | 3.5–5 |

Use the fixed extra acceleration from the simulation specification on accelerated burst heads. For ordinary launch motes choose S in 0–0.3, for star motes about 0.1–0.4, for long glitter about 0.01–0.04 for both kinds of mote. Use independent uniform draws for these group limits. Size factors relative to a normal head are approximately 1.12 for launch motes and 0.64 for star motes, before individual size variation.

## Directions and speed

**Reference.** At ignition take the normalized parent velocity as axis N. The launch tilt and the time of ignition thus affect the orientation of every ring. For a stationary parent use +Y. Make a perpendicular unit vector P by crossing N with the least-aligned coordinate axis and normalizing. Let Q = N × P.

Choose polar bounds α and β once for the group. For each star choose azimuth φ uniformly over a full revolution and μ uniformly between cos β and cos α. Then

```math
D_{star} = \mu N + \sqrt{\max(0,1-\mu^2)} (P\cos\phi + Q\sin\phi).
```

Use μ = 0 for a ring. Full spheres use μ in [−1,1]. Sampling the angle itself uniformly creates artificial hot spots at the poles. Never normalize a zero vector.

**Reference.** Choose each group's shape independently. Select a full sphere with 30% probability. Otherwise choose a ring with conditional probability 40%. This gives 30% spheres, 28% rings and 42% variable bands. For a band set α = U(0,π/2) and β = min(π, α + U(0,π)). The clamp creates a real concentration at π. Do not draw β uniformly from α to π.

Choose base speed b = U(1,3) once per group. For the companion of a dense bloom add 2 to b. Choose a spread w from U(0,0.1) with probability 40% or U(0,1) otherwise. For each star use velocity 1.9 U(b,b+w) times the unit direction above. This multiplier belongs to burst emission only.

## Color relationships and flash

**Reference.** Choose a primary RGB triple with independent components in [0,1]. The shell rises from white toward that triple. Terminal stars generally evolve toward warm amber around (0.7,0.4,0). Choose a separate companion triple. A carrier ends at (U(0,1),0.4,0) and pass that color to its new group. Motes take their emitter group's color endpoints. The original brightness setting scales the shell palette by gamma/10, with default gamma 10. This is a linear gain, not a display transfer exponent. Keep the separate warm cloud at its own palette. Keep the initially muted colors. Saturated white centers should emerge through overlap.

At every normal shell or carrier death include a tight spray of warm embers. Use one per primary child before capacity limits, excluding companions, with lifetime U(0.5,1.5), gravity 0.3, size factor 0.4, isotropic speed 0.2–0.5 before the burst multiplier. Cool from orange (1,0.5,0.2) toward (0.25,0.12,0.05). Test the flash separately from the halo. It must disperse into individual points as it fades.

### Burst flash

**Reference.** Also emit one separate luminous particle at each bursting parent's death, including a carrier whose child count happens to be zero. Ordinary terminal stars do not create this flash. It is distinct from the moving head halo and the many tiny warm embers.

| Parent | Flash lifetime | Size factor | Initial color |
| --- | ---: | ---: | --- |
| Normal shell | 0.4 s | 49 | 0.8 times the primary birth RGB |
| Carrier | 0.4 s | 13.5 | 0.5 times the carrier destination RGB |

The flash has zero gravity and ordinary drag. Give it a direction perpendicular to the final parent velocity, uniform in azimuth, with speed 1.9 U(1.9,2). Its color endpoints coincide. Use [the contracting flash layer](RENDERING.md) for its additional fade and shrinking footprint. A smaller 0.1 s descriptor exists, but the ordinary terminal expiry path skips burst processing. Do not flash every dying point.
