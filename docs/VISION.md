# Vision

A procedural planet generator as one native binary: give it a type and a seed, get the same world
every time, and fly around it.

## Why
- **Dogfood machin** on GPU-heavy work: direct OpenGL through C FFI, float and 3D textures,
  multiple render targets. Gaps found here become machin issues and PRs.
- Upstream already shows what good looks like, so progress can be checked by comparison.

## Principles
- Reuse upstream GLSL where possible; port the logic to MFL.
- Determinism: a world is its type and seed.
- Agent-first: everything the window can show can also be rendered to an image from the CLI.
- Small slices that run, not a big translation that doesn't.

## Non-goals (for now)
A browser build, the HTML interface, video export, music and audio, all 101 world types.
