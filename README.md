# Minecraft PS2 – Dream Edition

An original voxel sandbox project targeting real PlayStation 2 hardware. This is not an official Minecraft port and contains no Mojang-owned game assets.

## Current implementation

**Milestone 1 – voxel terrain core**

- PS2SDK homebrew project structure and ELF build target.
- DualShock 2 polling through PS2SDK `libpad`.
- One deterministic procedural terrain chunk (16 × 32 × 16).
- Compact one-byte block IDs: air, grass, dirt, and stone.
- Visible-face extraction: faces touching air are emitted through a callback.
- No dynamic allocation is required by the chunk generator or face traversal.

The current program generates and measures one chunk, then displays controller input. It does **not** yet render the terrain as 3D graphics.

## Build requirements

- A configured PS2SDK installation.
- The PS2SDK EE compiler and libraries.
- `PS2SDK` environment variable set to the SDK directory.

Build from the repository root:

```sh
make
```

Expected output: `build/MinecraftPS2Dream.elf`.

This build has not yet been verified against a local PS2SDK toolchain or on a physical console. SDK versions and environment setup can affect the sample make rules.

## Current controls

The current screen reports DualShock 2 button states. Gameplay movement and block interaction are not implemented yet.

## Terrain design

- Chunk dimensions: 16 × 32 × 16.
- Block storage: 8,192 bytes per chunk.
- Terrain height is deterministic from world coordinates.
- Face extraction omits faces between two solid blocks.
- Out-of-chunk reads currently return air. A future chunk manager must supply neighboring chunk data to avoid temporary boundary faces between loaded chunks.

## Roadmap

1. [x] Project foundation and controller polling.
2. [x] Deterministic chunk generation and visible-face extraction.
3. [ ] Graphics initialization and a textured 3D test scene.
4. [ ] Camera and player movement.
5. [ ] Neighbor-aware chunk streaming with a strict memory budget.
6. [ ] Block selection, placement, and removal.
7. [ ] Original texture atlas, lighting, and basic world ambience.
8. [ ] Save/load system.
9. [ ] Performance profiling and testing on real PS2 hardware.

## Memory constraints

The PS2 has 32 MB of main RAM and 4 MB of embedded graphics memory. The intended world is procedurally addressable, but only a bounded set of nearby chunks and their render data should be resident at a time. Infinite world coordinates do not mean infinite memory.

## Project layout

```text
src/main.c   PS2 entry point, terrain smoke test, and controller polling
src/world.h  Chunk and block definitions
src/world.c  Deterministic procedural chunk generation
src/mesh.h   Visible-face interface
src/mesh.c   Neighbor checks and visible-face extraction
Makefile     PS2SDK build rules
```

## Assets and licensing

All project code and assets should be original. Do not add Minecraft source code, textures, sounds, logos, or other proprietary Mojang assets. The game may use an original voxel visual style.
