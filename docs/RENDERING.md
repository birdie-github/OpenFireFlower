# From particles to light

Use [the simulation](SPECIFICATION.md) and [effect recipes](EFFECTS.md) as inputs. Keep a black background. The moving viewpoint, foreshortening, fading streaks and additive highlights should carry the image. Start without terrain, smoke, stars, screen-wide bloom, audio, UI chrome or a persistence buffer.

## View

**Reference.** With time t in seconds and angles in radians, use

```math
\begin{aligned}
r &= 25 + 10\sin(2\pi t/120) \\
a &= 2\pi t/128 \\
e &= (\pi/12)(1+\sin(2\pi t/250)) \\
E &= (0,12,0)+r(\sin a\cos e, \sin e, \cos a\cos e).
\end{aligned}
```

Aim from eye E at T = (0,10,0). The orbit center and aim point have different heights. Use world up Y. With F = normalize(T−E), R = normalize(F × Y), U = R × F, express point p as the three dot products of p−E against R, U and F respectively. Positive depth is in front. At t = 0 the eye is approximately (0,18.47048,24.14815). Camera distance to the orbit center ranges from 15 to 35. Freezing the camera freezes its own time only.

The reference frustum at near distance 1 extends to ±0.4 horizontally and ±0.3 vertically, with far distance 400. Vertical field of view is about 33.40°. Match this at 4:3. **Design** — for aspect A = width/height use vertical extent b = max(0.3, 0.4/A) and horizontal extent Ab. Project view coordinates (x,y,z) to normalized device coordinates (x/(Abz), y/(bz)). This expands the view on the longer axis. Keep a 4:3 comparison mode and preserve circles on portrait displays. Cull behind-camera sprites and clip the near plane without stretching geometry across the screen. Include the tail and halo when testing screen bounds.

## Shape of a spark

**Reference.** The light is textured geometry facing the viewer. A particle may have several overlapping components. Tiny trail deposits are cheaper than moving heads. Their positions persist through physics, without retaining the previous framebuffer. All light adds using source and destination factors ONE and ONE. Disable depth writes, opaque occlusion between sparks and face culling. No depth sort is required for the light pass.

**Design fit.** These formulas reconstruct the characteristic footprint. The precise legacy rasterization, filtering and display transfer are unverified. Work in the R,U plane in world units before perspective division.

1. Let s be the particle size factor. Use radius q ≈ 0.129 s / √2, with a further factor 0.8 at Maximum. Change overall intensity separately. An ordinary radius at depth 25 spans roughly 2.9 pixels at 480 pixels high and 4:3.
2. Let v be world velocity and w = v − F(v·F). Use normalized w as the longitudinal direction L and a perpendicular unit vector B in the image plane. Fall back to U and R for near-zero projected motion. Keep a symmetric footprint for trail deposits, glitter and heads emitting persistent trails.
3. Let u be fractional age, τ be age in seconds and c be 1 for a shell or carrier with a positive minimum child count, otherwise 0. For stretchable heads start with length multiplier M = 1 + 5.25 (1.2 + c) |w| clamp(τ−0.1,0,1) (1−u). For symmetric footprints use M = 1. A fast ascending rocket should look like a fine luminous needle with a white tip. Check this gain against real playback before changing physics.
4. Relative to the center use corners qL, qB, −qB and −MqL in strip order. Assign texture coordinates (0,0), (1,0), (0,1), (1,1). Fade vertex color to black at the last corner. This puts the longest edge along the flight path and the bright tip ahead of the tail. Use just this layer for detached motes.
5. Add a narrower core for other heads. Start with the front and side dimensions scaled by 0.3 and the rear reach by 0.8. Add a small unstretched head highlight. For the two elongated layers a useful gain is 0.5 + 2 |normalize(v)·F|. For symmetric cases start with unit gain. Scale the highlight by 0.5 |v·F| times the unboosted color. Use finite fallbacks when v is zero.
6. Give shells and carriers a much broader soft halo. Starting radius is about 17q, or 23.8q while emitting a trail. Multiply radius by 1.3 for a bursting head and again by 1.3 for trail emission. Start at 0.2 times the base color, doubled for bursting heads and multiplied by 1.2 for emitters. Fade by min(1,4(1−u)). Use an independent radial profile. Keep halos scarce. A halo on every spark washes out the dark gaps that define a ring.

## Original procedural artwork for this project

**Design.** Derive two smooth masks analytically. For UV in [0,1]² let ρ = length(2 UV − 1). Outside the unit disk output zero. Inside, try sqrt(max(0,1−ρ²)) for the spark and (1−ρ)² for the halo. Evaluate in a shader or generate a small single-channel texture at startup. Clamp at edges, filter linearly and antialias the boundary. Never extract, fit pixel-for-pixel or embed the old resources. These are starting curves for new artwork.

Use the [color envelopes](SPECIFICATION.md) before the radial mask. Accumulate RGB once per layer. Avoid multiplying by coverage twice. Start with additive accumulation into an ordinary normalized color target, black clear and unity gain. Document the actual framebuffer encoding. Avoid accidental double sRGB conversion. Use a fixed exposure for comparisons. Overlapping colors can clip to white. Isolated dim points should remain visible. Tune relative layer gains before considering a display transfer adjustment. The original gamma control's exact perceptual response and optional lens effects remain open questions.

## Efficient submission

**Design.** Keep the simulation independent of graphics. Generate compact instance data from visible particles. Reuse a unit mesh or derive its corners from vertex indices. Share the basis, time and projection across a frame. Group light layers by material and submit a bounded number of instanced batches. Use a common shader body with small platform preambles if practical. An atlas is optional. Fixed state and a shared procedural mask can eliminate texture switches.

Avoid per-particle driver calls, CPU readbacks, per-frame shader compilation and allocation proportional to the lifetime of the show. Preserve subpixel light smoothly. If reducing fill cost, measure a lower-resolution halo pass separately. Leave the core sharp. Never reduce emission counts based on measured FPS in comparison mode.
