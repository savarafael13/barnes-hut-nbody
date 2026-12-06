# Barnes-Hut 3D N-Body

A real-time 3D gravitational N-body simulator written in C++20 using the Barnes-Hut octree algorithm, OpenMP, 3D Morton sorting, and raylib for rendering.

![Colliding galaxies](assets/merger.gif)

Defaults to 12,500 particles in a colliding disk galaxies setup (you can also switch to a single disk). Particles are colored by gravitational acceleration magnitude (`|a|`) from blue in the outer tidal arms to gold in the dense cores.

## How it works

Direct N-body gravity is $O(N^2)$, which crawls past a few thousand particles. To run in real time on CPU, each simulation step uses:

- **Barnes-Hut octree ($O(N \log N)$):** Builds an octree over the bounding cube of all particles and approximates far-away clusters by their center of mass whenever `s / d < theta` (default `theta = 0.75`).
- **Leapfrog integration:** Symplectic Kick-Drift-Kick (`0.5*dt` kick, `dt` drift, force step, `0.5*dt` kick) with gravitational softening (`eps = 0.01`) so close encounters don't blow up.
- **SoA layout + compact cache-aligned nodes:** `ParticleSystem` stores positions, velocities, accelerations, and masses as separate flat arrays (Struct-of-Arrays). `Node` omits cell centers (recomputing them during traversal) to shrink from 68B to 56B, aligned to 64-byte cache lines (`alignas(64)`).
- **3D Morton (Z-order) sorting:** Quantizes particle coordinates to 10 bits per axis and interleaves them in `(z, y, x)` order to match octree octants, sorting the SoA arrays every step before building the tree so nearby particles sit next to each other in memory.
- **Iterative walk + OpenMP:** Force evaluation uses a stack-based iterative traversal (`walkIterative`) parallelized across particles with `#pragma omp parallel for schedule(dynamic, 64)`.

### Debug Overlays (`O`)

You can cycle overlays live with `O` to inspect the octree grid and the exact Barnes-Hut walk for a single star:

![Octree grid during galaxy collision](assets/octree_collision.gif)

![Single-particle Barnes-Hut force walk](assets/force_walk.png)
*Force walk for one outer star (pink circle): fine cells nearby, larger accepted cells (`s / d < theta`) further out, and lines to each accepted cell's center of mass.*

## Benchmarks

Run via `./cmake-build-release/nbody --bench` on a **ThinkPad T480s** (Release build `-O3 -march=native`, `theta = 0.75`, 8 OpenMP threads):

| N | Naive (ms/step) | BH 1-Thread (ms/step) | BH OpenMP No-Morton (ms/step) | BH OpenMP + Morton (ms/step) | Speedup vs Naive |
|---:|---:|---:|---:|---:|---:|
| 1000 | 3.42 | 1.58 | 3.96 | 0.38 | 9.0x |
| 2500 | 16.84 | 3.10 | 1.14 | 1.07 | 15.8x |
| 5000 | 66.54 | 7.10 | 2.66 | 2.23 | 29.8x |
| 10000 | 267.55 | 15.51 | 5.91 | 4.95 | 54.1x |
| 25000 | 1673.95 | 46.54 | 18.11 | 14.54 | 115.1x |
| 50000 | - | 102.76 | 40.10 | 30.65 | - |
| 100000 | - | 228.62 | 100.42 | 64.45 | - |

- At 25k particles, Barnes-Hut + OpenMP + Morton is **115.1x faster** than naive $O(N^2)$ and stays under 15 ms/step.
- At 100k particles, Morton sorting cuts OpenMP step time from `100.42 ms` down to `64.45 ms` (~1.56x faster) purely from better cache locality.
- (At `N = 1000`, `BH OpenMP No-Morton` is slower than `BH 1-Thread` due to OpenMP thread scheduling overhead and `BH_Single` having Morton sorting enabled in `bench.cpp`.)

## Build & Run

Requires CMake 3.20+, a C++20 compiler, and OpenMP. CMake pulls `raylib 5.5` automatically via `FetchContent` (on Linux you'll need the usual OpenGL/X11 dev packages for raylib).

Build in **Release** mode so `-O3 -march=native` is enabled:

```bash
cmake -S . -B cmake-build-release -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-release -j
```

Run the viewer or benchmark:

```bash
./cmake-build-release/nbody
./cmake-build-release/nbody --bench
```

## Controls

| Key / Mouse | Action |
|---|---|
| `Space` | Pause / resume |
| `1` / `2` | Preset 1 (colliding galaxies) / Preset 2 (single disk) |
| `R` | Reset simulation |
| `O` | Cycle overlay (Off / Octree grid / BH walk / Both) |
| `Up` / `Down` | Adjust `theta` (`0.15` to `1.50`) |
| `A` | Toggle auto-orbit |
| `C` | Reset camera pan |
| `H` | Hide / show HUD |
| Left-drag | Rotate camera |
| Right-drag | Pan |
| Scroll | Zoom |

## License

MIT ([LICENSE](LICENSE))
