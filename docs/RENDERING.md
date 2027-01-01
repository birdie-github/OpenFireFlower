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

1. Let s be the particle size factor. Use radius q ≈ 0.12857 s / √2, with a further factor 0.8 at Maximum. Apply the same scale reduction to derived layer widths. Change overall intensity separately. An ordinary radius at depth 25 spans roughly 2.9 pixels at 480 pixels high and 4:3.
2. Let v be world velocity and w = v − F(v·F). For a stretchable spark use L = normalize(w) and B = L × F. Fall back to U and R for near-zero projected motion. For trail deposits, glitter and heads emitting persistent trails always use fixed camera axes L = U and B = R, regardless of motion.
3. Let u be fractional age, τ be age in seconds and c be 1 for a shell or carrier with a positive minimum child count, otherwise 0. For stretchable heads start with length multiplier M = 1 + 4.5 (1.2 + c) |w| clamp(τ−0.1,0,1) (1−u). For symmetric footprints use M = 1. The factor 4.5 is the product of 1.5 and 3 in the reference. A fast ascending rocket should look like a fine luminous needle with a white tip. Check this gain against real playback before changing physics.
4. Relative to the center use corners qL, qB, −qB and −MqL in strip order. Assign texture coordinates (0,0), (1,0), (0,1), (1,1). Fade vertex color to black at the last corner. This puts the longest edge along the flight path and the bright tip ahead of the tail. Use just this layer for detached motes.
5. Add a narrower core for other heads. In strip order use q times the four offsets 0.3L, 0.3(B−L), 0.3(L−B), −0.8ML. Retain the black last corner. Add a small unstretched head highlight with offsets q times L, B, −B and −L, all four corners lit. For the two elongated layers a useful gain is 0.5 + 2 |normalize(v)·F|. For symmetric cases start with unit gain. Scale the highlight by 0.5 max(0, −v·F) times the unboosted color. The original submits a signed projection onto the camera’s backward axis, with negative color clamped away. Receding sparks do not get the same highlight as approaching ones. Use finite fallbacks when v is zero.
6. Give shells and carriers a much broader soft halo. Starting radius is about 17q, or 23.8q while emitting a trail. Multiply radius by 1.3 for a bursting head and again by 1.3 for trail emission. Start at 0.2 times the base color, doubled for bursting heads and multiplied by 1.2 for emitters. Fade by min(1,4(1−u)). Use an independent radial profile. Keep halos scarce. A halo on every spark washes out the dark gaps that define a ring.

### Contracting flash layer

The [burst flash](EFFECTS.md) has its own moving center. For fractional age u, take the remaining fraction r = 1−u. Multiply q by 2r **after** applying the flash size factor. Multiply the ordinary time-dependent color by r as well. Draw the three head components with the soft mask instead of the hard spark mask. No attached halo is added. Restore the normal mask for the next spark. At half life the radius is the unmodified q for that flash and its pre-directional intensity is half its birth intensity. At three quarters the factors are 0.5 and 0.1875, respectively.

### Lens ghosts

**Reference.** Above Low detail the original has an additional view-dependent effect for halo sources and contracting flashes. It projects the source into camera space and rejects points behind the viewer or outside the original view. A chain of ten faint reflections lies on the line through the source and screen center. The source must satisfy |x/z| < 0.4 and |y/z| < 0.3 at 4:3. Use the adjusted frustum for other aspects. These are independent of the 3D particle population. The experimental renderer did not draw them.

**Design fit.** Implement as a separately switchable, batched screen pass. For a projected source offset P from center, place soft disks and occasional rings along that line. Start with four at offsets 0.25P, 0.5P, 0.75P and P, and six opposite the source from −0.25P out to −1.75P. Fit the arrangement against playback, since camera-space depth signs affect the apparent direction. Vary their size, using small bright spots among larger faint ones. Fade with depth using a multiplier near min(2,20/(1+z)) for positive depth z. Keep the effect subtle and preserve the hue of the emitter. Suppress it at Low. Validate the exact handedness, relative intensities and falloff with native playback before making any stronger fidelity claim. Avoid a whole-screen bloom approximation.

## Original procedural artwork for this project

**Design.** Derive two smooth masks analytically. For UV in [0,1]² let ρ = length(2 UV − 1). Outside the unit disk output zero. Inside, try sqrt(max(0,1−ρ²)) for the spark and (1−ρ)² for the halo. Evaluate in a shader or generate a small single-channel texture at startup. Clamp at edges, filter linearly and antialias the boundary. Never extract, fit pixel-for-pixel or embed the old resources. These are starting curves for new artwork.

Use the [color envelopes](SPECIFICATION.md) before the radial mask. Accumulate RGB once per layer. Avoid multiplying by coverage twice. Start with additive accumulation into an ordinary normalized color target, black clear and unity gain. Document the actual framebuffer encoding. Avoid accidental double sRGB conversion. Use a fixed exposure for comparisons. Overlapping colors can clip to white. Isolated dim points should remain visible. Tune relative layer gains before considering a display transfer adjustment. Treat the original gamma setting as a palette gain as described in [the color rules](EFFECTS.md). Display encoding and optical appearance still need native comparison.

## Efficient submission

**Design.** Keep the simulation independent of graphics. Generate compact instance data from visible particles. Reuse a unit mesh or derive its corners from vertex indices. Share the basis, time and projection across a frame. Group light layers by material and submit a bounded number of instanced batches. Use a common shader body with small platform preambles if practical. An atlas is optional. Fixed state and a shared procedural mask can eliminate texture switches.

Avoid per-particle driver calls, CPU readbacks, per-frame shader compilation and allocation proportional to the lifetime of the show. Preserve subpixel light smoothly. If reducing fill cost, measure a lower-resolution halo pass separately. Leave the core sharp. Never reduce emission counts based on measured FPS in comparison mode.

## Desktop development build

The optional player uses [SDL3](https://github.com/libsdl-org/SDL/blob/main/LICENSE.txt) (zlib license) for the window, input, clock and context. It is the only added direct library dependency. The Windows and macOS source-checkout instructions link SDL3 statically. Shared builds require the matching runtime library. Keep applicable dependency notices with distributions. No graphics SDK, SDL or GL loader is needed for the default headless build.

| Backend | Context and shader requirements | Verification |
| --- | --- | --- |
| Linux | OpenGL 3.3 core, GLSL 330 core, double buffering | Rendered with SDL 3.2.10 on Mesa llvmpipe offscreen and X11, including an offscreen 3.3 check |
| [Windows x64](WINDOWS.md) | OpenGL 3.3 core, GLSL 330 core | Configuration and C++ syntax checked. Driver checks pending |
| [macOS](MACOS.md) | OpenGL 4.1 forward-compatible core, GLSL 330 core | Configuration and C++ syntax checked for arm64 and x86_64. Native checks pending |
| Android target | OpenGL ES 3.0, GLSL ES 300 with highp float and int declarations | Arm64 library linked. Native context recreation exercised on Mesa ES 3.2. [Android device checks](ANDROID.md) pending |
| Browser target | WebGL 2, GLSL ES 300 with the same precision declarations | Tested with Emscripten 4.0.20 and headless Chrome 151 using SwiftShader |

All three baselines include vertex arrays, instanced arrays with divisors, integer attributes, vertex IDs, fragment derivatives and additive blending. No optional extension or floating-point color attachment is required. See [WebGL 2 instancing](https://developer.mozilla.org/en-US/docs/Web/API/WebGL2RenderingContext/vertexAttribDivisor) and [OpenGL attribute divisors](https://docs.gl/gl3/glVertexAttribDivisor). WebGL 1 and ES 2 are outside this build.

The desktop player owns one context. It checks the version and profile and resolves GL functions with [SDL_GL_GetProcAddress](https://wiki.libsdl.org/SDL3/SDL_GL_GetProcAddress) after making the context current. A future host replacing the context must reload its entry points. Each nonempty frame streams one 64-byte record per visible particle and issues one instanced triangle draw for particles. A second draw batches [lens ghosts](CALIBRATION.md) when enabled above Low detail and at least one source qualifies. The vertex shader collapses unused layers. The fragment shader evaluates the procedural masks. The tested back buffer reported sRGB encoding with automatic sRGB conversion disabled. The player uses unity gain and ONE/ONE blending. Only test and calibration tools read pixels back.

For software verification on Linux with Mesa and the SDL offscreen driver run

```sh
SDL_VIDEO_DRIVER=offscreen EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1 ../desktop/openfireflower --smoke
```

The test compares nonblack RGB checksums within the same run for all seven scenes. It exercises the input handler with synthetic events, resizes to portrait and submits batches of 1, 1,000 and 38,000 instances. This does not measure hardware performance or verify window manager behavior.

The web host uses the same renderer with GLES entry points supplied by Emscripten. It sizes the drawing buffer in device pixels, suspends animation callbacks while hidden and resets the frame clock on resume. Context loss discards graphics resources while preserving the simulation. Restoration recreates the shader program, vertex array and instance buffer. The browser smoke test checks changing nonblack pixel hashes before and after forced context loss, a lifecycle freeze and resume, simulated visibility changes, touch and keyboard events, fullscreen, portrait resize and the WebGL-disabled fallback.
