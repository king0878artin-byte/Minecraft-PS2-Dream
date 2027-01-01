# Minecraft PS2 – Dream Edition

An original voxel sandbox project targeting real PlayStation 2 hardware. This is not an official Minecraft port and contains no Mojang-owned game assets.

## Current implementation

**Milestone 5 – 36-slot inventory data model and hotbar selection**

- PS2SDK homebrew project and ELF build target.
- DualShock 2 polling through `libpad`.
- Deterministic procedural terrain chunk (16 × 32 × 16).
- One-byte block IDs: air, grass, dirt, and stone.
- Visible-face extraction that omits faces between solid blocks.
- gsKit Graphics Synthesizer initialization and GIF DMA setup.
- Isometric projection of visible block faces as colored quads.
- D-pad moves the player across the terrain grid; Start resets the player to the spawn point.
- A bright marker indicates the player's current tile.
- Ground height is recalculated after each step, so the marker follows terrain elevation.
- L1 removes the top block in the player's current column; the removed block is added to a capped 64-block inventory.
- R1 places a dirt block above the player's current column.
- SELECT toggles Survival and Creative modes. Survival starts with 32 blocks and consumes one per placement; Creative placement does not consume inventory.

The current renderer draws a single generated chunk with flat original colors. It is a graphics milestone, not yet a full first-person game: there is no perspective camera, animated player model, directional block targeting, visible inventory UI, survival mobs, caves, villages, strongholds, portals, or multi-chunk streaming. Building and breaking currently operate on the top block in the player's current column. The inventory is implemented as game data, but its 36 slots and stack counts are not yet drawn on screen.

## Build requirements

- A configured PS2SDK / PS2Toolchain installation.
- gsKit and dmaKit installed under `$(PS2DEV)/gsKit`.
- `PS2SDK` and `PS2DEV` environment variables set.

The Makefile adds the gsKit include and library paths and links `-lgskit -ldmakit`.

Build from the repository root:

```sh
make
```

Expected output: `build/MinecraftPS2Dream.elf`.

This repository update has not been compiled against a local PS2SDK/gsKit installation or tested on a physical console. Build compatibility must be confirmed with the exact installed toolchain.

## Controls

- D-pad: move one tile across the terrain.
- L1: break the top block in the current column.\n- R1: place a dirt block above the current column.\n- Select: toggle Survival / Creative.\n- Start: return to the spawn tile.

## Rendering notes

- The Graphics Synthesizer is initialized through gsKit.
- The GIF DMA channel is initialized through dmaKit.
- Visible block faces are projected on the CPU and submitted as GS quads.
- The initial view draws top faces and two side directions to create an isometric scene.
- Colors are generated in code; no proprietary Minecraft textures are used.
- The first renderer is intentionally small and bounded to one chunk.

## Terrain design

- Chunk dimensions: 16 × 32 × 16.
- Block storage: 8,192 bytes per chunk.
- Terrain height is deterministic from world coordinates.
- Face extraction omits faces between two solid blocks.
- Out-of-chunk reads currently return air. A future chunk manager must provide neighboring chunk data to avoid temporary boundary faces between loaded chunks.

## Roadmap

1. [x] Project foundation and controller polling.
2. [x] Deterministic chunk generation and visible-face extraction.
3. [x] Graphics initialization and an isometric colored voxel scene.
4. [x] Basic grid movement and terrain-height following.\n5. [ ] Perspective camera and animated player model.
5. [ ] Neighbor-aware chunk streaming with a strict memory budget.
6. [ ] Block selection, placement, and removal.
7. [ ] Original texture atlas, lighting, and basic world ambience.
8. [ ] Save/load system.
9. [ ] Performance profiling and testing on real PS2 hardware.

## Memory constraints

The PS2 has 32 MB of main RAM and 4 MB of embedded graphics memory. The intended world is procedurally addressable, but only a bounded set of nearby chunks and their render data should be resident at a time. Infinite world coordinates do not mean infinite memory.

## Project layout

```text
src/main.c       PS2 entry point, controller input, and game-mode handling
src/world.h      Chunk, block definitions, and block editing
src/world.c      Procedural generation and safe block read/write helpers
src/mesh.h       Visible-face interface
src/mesh.c       Neighbor checks and visible-face extraction
src/player.h     Player position and movement interface\nsrc/player.c     Grid movement, inventory stacks, and block editing\nsrc/renderer.h   gsKit renderer interface
src/renderer.c   GS initialization and isometric voxel drawing
Makefile         PS2SDK + gsKit build rules
```

## Assets and licensing

All project code and assets should be original. Do not add Minecraft source code, textures, sounds, logos, or other proprietary Mojang assets. The game may use an original voxel visual style.
