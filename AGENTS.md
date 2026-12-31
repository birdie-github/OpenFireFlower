# Working on OpenFireFlower

Read [README.md](README.md), [the simulation contract](docs/SPECIFICATION.md) and [the task list](docs/TASKS.md) first. Follow the linked effect, rendering and validation documents for the current task. These Markdown files are sufficient inputs for a fresh session.

## Independent implementation

- Write new code from the behavior descriptions. Use your own abstractions, storage layout, mathematics where equivalent, shader design and tests. Preserve the credit to magna.
- Keep previous ports, original binaries, disassembly, resource dumps, translated routines, original images and copied source outside the implementation process and Git history. Do not seek them out to fill a gap. Produce textures procedurally. Use ordinary platform documentation as needed.
- Distinguish reference relationships, sample estimates and project decisions. When a choice is missing, make a small documented assumption, add a test and mark it for calibration. Do not claim native fidelity based on a passing internal test.
- Check third-party licenses and record dependencies. Do not apply the project license to someone else's work or assume the original freeware grant covers adaptations.

## Task workflow

When asked to complete the next task, take the first unchecked task whose prerequisites are met. Inspect the working tree and preserve unrelated edits. Complete that task and its tests, update the checkbox and add a short evidence note with commands and limitations. Then stop. Follow any different scope the user gives. Commit and push only when authorized. Never force-push shared history.

For an empty codebase start at T01. Avoid speculative infrastructure. Add directories when they first have real contents. Keep README build and run instructions current as targets become usable. Make CI and local builds use the same commands where possible. Mark a target tested only when the relevant tests ran. Cross-compilation alone does not establish runtime behavior.

## Engineering boundaries

- Keep the shared deterministic simulation free of platform libraries, graphics objects, wall-clock reads and file I/O. Supply time steps, seeds and options from outside. Tests must run headless.
- Use one simulation for all targets. Keep the render interface independent of the host event loop. Keep shared shaders and procedural light consistent across targets. Avoid platform conditionals in physics.
- Prefer the standard library, platform facilities and a small explicit dependency set. Keep toolchain dependencies separate from shipped dependencies. Justify new runtime dependencies and document packaging implications.
- Bound memory and event work. Guard degenerate directions and invalid lifetimes. Exercise the numerical fixtures, compiler warnings and available sanitizers. Profile before adding threads, SIMD or GPU simulation.
- A screensaver-like view should start automatically, keep the sky unobstructed and stop consuming frame time when hidden. Preserve accessible on-demand controls and a reliable exit. Never change OS screensaver or power settings implicitly.
