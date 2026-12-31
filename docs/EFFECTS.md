# Composing the fireworks

Use [the simulation rules](SPECIFICATION.md) for units, clocks, motion, color and evidence labels. The names here describe motion. They are project terminology. Treat the numbers as starting points for matching a distribution of shows. The selectors bias the show rather than picking seven individual shapes.

## Anatomy of a shell

A **shell** rises for 2.5 s. Its death produces a primary group, an optional companion group at the same origin and a short warm cloud. A **star** is a luminous moving point. A **carrier** is a star that bursts again. Its children start where it expires, so their centers spread through space and ignite at different times. **Motes** are the small moving points left along a trail. They neither spawn children nor emit trails.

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

**Design.** Use the following joint choices instead of flipping an independent coin for each column.

- For selectors 0–4, occasionally substitute a mixed shell (start at 5%). Otherwise use the corresponding family below. Add an independent companion to about 60% of standard shells and 35% of long glitter shells.
- For mixed selectors draw one base family from 0–4 with respective weights 40, 30, 12, 8, 10 percent. Use about 80% companion probability. Do not recurse into mixed selection. Allow the ordinary envelope on about half of mixed direct blooms. Use the same sampler for 5 and 6.
- Give standard groups an approximately 8% chance of glitter. Inherit the choice for the companion and descendants. Long glitter always sparkles and slows the next launch. Avoid unrelated per-star switches between recipes.

### Counts and variants

**Estimates.** The following are rounded spans for primary counts drawn at launch. For a simple implementation sample a uniform integer in the indicated range, including endpoints. Rounding and tiny populations are particularly uncertain. Values describe the initial group alone. Motes can dominate the live population.

| Primary group | Low | Medium / High | Maximum |
| --- | ---: | ---: | ---: |
| Direct bloom | 103–215 | 154–322 | 607–945 |
| Dense bloom | 603–715 | 904–1,072 | 2,107–2,445 |
| Carriers without trails | 3–15 | 4–22 | 7–45 |
| Streaming stars | 35–71 | 52–107 | 203–315 |
| Close-spaced trails | 12–23 | 18–35 | 68–105 |
| Streaming carriers | 1–5 | 2–7 | 3–15 |
| Carriers with close-spaced trails | 1 | 1–2 | 1–5 |

**Reference and design.** Companion count is roughly half a second draw from the same span, plus 0–49 stars. The companion is a terminal group even when the primary group consists of carriers. Give it its own hue and shape. For each carrier choose a fresh child count from zero up to roughly 25 times the density setting without trails, or a third of that with trails. At density 3 these upper bounds are 75 and 25. Use half-open ranges for child draws. Stop after this generation.

### Recipes

1. **Selector 0.** Direct bloom. About one in eight is dense. Primary lifetime U(2,2.5), delayed pulse. Companion U(1,2.5), ordinary or delayed with equal probability. A warm flash precedes the delayed shell becoming fully visible.
2. **Selector 1.** Carriers without trails. Draw a shared lower fuse bound U(0,1.6) and give each carrier a lifetime from that lower bound to 2 s. Give carriers a halo. Each releases a group with lifetime U(1,2.5). About half the child groups use a delayed pulse. The companion ignites at the original center.
3. **Selector 2.** Both launch and burst leave trails. Use the standard, close-spaced or accelerated variant below. Most heads retain the ordinary envelope. Leave room between leading points and cooling trails.
4. **Selector 3.** Use the carrier fuse rule from selector 1 and the streaming carrier count. Both carriers and their children emit trails. Use the variant's terminal lifetime for the children, as for a companion. This produces small sprays scattered along expanding paths.
5. **Selector 4.** Slow glitter. Roughly one in six uses streaming carriers with the normal carrier fuse and long-lived children. All other shells use the streaming star count. Use weak lateral drift for the motes. The longest streamers fall substantially before extinction.

**Estimated timing with design defaults.** Choose the streaming variant once per shell for selectors 2 and 3. Start with weights 40%, 40%, 20% in table order. The last row is reserved for selector 4. All values are seconds. Sample terminal stars independently. Use a positive floor of one tick.

| Variant | Launch spacing | Star spacing | Direct primary life | Companion / child life | Launch mote base life | Star mote base life |
| --- | ---: | ---: | --- | --- | ---: | --- |
| Standard | 0.020 | 0.080 | 2–2.5 | 1–2.5 | 1.40 | 1–2 |
| Close-spaced | 0.020/3 | 0.080/3 | 3–3.5 | 2–3.5 | 1.65 | 1.5–2.5 |
| Accelerated | 0.010 | 0.040 | 1–1.5 | 0–1.5 | 1.15 | 0.5–1.5 |
| Long glitter | 0.020 | 0.080 | 5–5.5 | 4–5.5 | 2.15 | 3–4 |

Use the fixed extra acceleration from the simulation specification on accelerated burst heads. For ordinary launch motes choose S in 0–0.3, for star motes about 0.1–0.4, for long glitter about 0.01–0.05. Apply the emitter-age shortening rule to each mote. Size factors relative to a normal head are approximately 1.12 for launch motes and 0.64 for star motes, before individual size variation.

## Directions and speed

**Reference.** At ignition take the normalized parent velocity as axis N. The launch tilt and the time of ignition thus affect the orientation of every ring. For a stationary parent use +Y. Make a perpendicular unit vector P by crossing N with the least-aligned coordinate axis and normalizing. Let Q = N × P.

Choose polar bounds α and β once for the group. For each star choose azimuth φ uniformly over a full revolution and μ uniformly between cos β and cos α. Then

```math
d = \mu N + \sqrt{\max(0,1-\mu^2)} (P\cos\phi + Q\sin\phi).
```

Use μ = 0 for a ring. Full spheres use μ in [−1,1]. Sampling the angle itself uniformly creates artificial hot spots at the poles. Never normalize a zero vector.

**Estimates and design.** Across the sample, approximately 30% of primary groups were full spheres and 30% rings. For the balance choose a variable band. Start with α = U(0,π/2) and β = U(α,π). Include narrow and broad bands. Draw separate bounds for companions.

Choose base speed b = U(1,3) once, then a positive spread w. A useful fit to the observed narrow and broad shells is an equal mixture of U(0,0.1) and U(0.1,1). For each star use velocity 1.9 U(b,b+w) d. Some companions reach b near 5. Start with a 10% chance of U(3,5) on direct bloom companions. The speed multiplier belongs to burst emission only.

## Color relationships and flash

**Estimates and design.** Choose a primary RGB triple with independent components in [0,1]. The shell rises from white toward that triple. Terminal stars generally evolve toward warm amber around (0.7,0.4,0). Choose a separate companion triple. A carrier can end at (U(0,1),0.4,0) and pass that color to its new group. Motes take their emitter group's color endpoints. Keep the initially muted colors. Saturated white centers should emerge through overlap.

At a burst include a tight spray of warm embers. A useful reference is one per primary child before capacity limits, lifetime U(0.5,1.5), gravity 0.3, size factor 0.4, isotropic speed 0.2–0.5 before the burst multiplier. Cool from orange (1,0.5,0.2) toward (0.25,0.12,0.05). Test the flash separately from the halo. It must disperse into individual points as it fades.
