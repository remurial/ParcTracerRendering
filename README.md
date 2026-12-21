# ParcTracerRendering

A small, dependency-free C++17 particle quad generator for desktop renderers,
including low-end PCs. It turns particle state into textured vertices; the
application supplies the graphics API, texture/material, and upload/draw calls.
Rendering uses caller-owned memory and performs no heap allocation.

## Features

- Camera-facing billboards and motion/camera-velocity stretched billboards.
- Particle size cap, per-particle rotation and color.
- UV-sheet tiling with lifetime-based animation cycles and a starting frame.
- Renderer enable/visibility flags, material ID, sorting layer/order, and bounds.
- Optional view-AABB culling, bounded output capacity, and whole-quad writes.

The design follows concepts documented by the legacy Unity 5.0
[`ParticleRenderer`](https://docs.unity3d.com/500/Documentation/ScriptReference/ParticleRenderer.html)
reference, without depending on Unity or adopting its API.

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The `particle_tracer_example` target demonstrates generating a reusable vertex
batch. Each quad's vertices are ordered bottom-left, bottom-right, top-right,
top-left; draw them with a reusable index pattern of `0, 1, 2, 0, 2, 3` per
particle. The output vertices are grouped in input-particle order; sort
particles before rendering if your blend mode needs back-to-front ordering.
`material_id` and sorting metadata are returned with the batch for the host
renderer to use.

## Basic use

```cpp
#include <array>
#include "parc_tracer/particle_renderer.hpp"

parc_tracer::ParticleRenderer renderer;
std::array<parc_tracer::Particle, 128> particles;
std::array<parc_tracer::Vertex, particles.size() * 4> vertices;

const auto batch = renderer.render(
    particles.data(), particles.size(), parc_tracer::Camera{}, nullptr,
    vertices.data(), vertices.size());
// Upload the vertices and matching quad indices; draw with batch.material_id.
```

Particle `size` is the full un-stretched quad width/height in world units and is
capped by `max_particle_size`. In stretched mode, weighted particle displacement
and camera velocity increase the quad's long axis up to `max_stretch_ratio`.
The camera basis vectors should be normalized and mutually perpendicular.
Animation advances through `uv_columns * uv_rows` cells over the particle's
lifetime, repeating according to `animation_cycles`. Bounds are inclusive
axis-aligned world-space bounds; invalid input particles are skipped and
reported in the returned counts.

The library deliberately does not own simulation state or sort particles. It
expects the caller to update particles, manage texture/material resources,
choose blend/depth states, and reuse a preallocated output buffer.
