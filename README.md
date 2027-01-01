# Minecraft PS2 – Dream Edition

An original voxel sandbox project targeting real PlayStation 2 hardware. This is not an official Minecraft port and contains no Mojang-owned game assets.

## Current implementation

**Milestone 5 – 36-slot inventory data model and hotbar selection**

- PS2SDK homebrew project and ELF build target.
- DualShock 2 polling through `libpad`.
- Deterministic procedural terrain chunk (16 × 32 × 16).
- Basic grass, dirt, and stone block types.
- Visible-face extraction and isometric colored-quad rendering.
- D-pad movement and a marker showing the player's grid position.
- Inventory data model with 36 slots: 27 main slots plus 9 hotbar slots.
- Each inventory stack holds up to 64 items.
- Survival starts with an empty inventory. Breaking a block collects its type; placing consumes the selected stack. No free starter blocks are granted.
- Creative placement does not consume inventory and can place dirt when the selected slot is empty.
- L2/R2 cycle the selected hotbar slot; L1 breaks the top block in the current column; R1 places the selected block; SELECT toggles game mode.

The inventory is currently implemented as game data only. Its slots, stack counts, and selected-slot highlight are not yet drawn on screen. Block targeting is still limited to the top block in the player's current column. The project does not yet contain survival mobs, caves, villages, strongholds, portals, or multi-chunk streaming.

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
- L1: break the top block in the current column.
- R1: place the selected hotbar block above the current column.
- L2 / R2: select the previous / next hotbar slot.
- Select: toggle Survival / Creative.
- Start: return to the spawn tile.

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
4. [x] Basic grid movement and terrain-height following.
5. [x] Basic block placement/removal and Survival/Creative toggle.
6. [x] 36-slot inventory data model and nine-slot hotbar selection.
7. [ ] Visible inventory/hotbar UI and directional block targeting.
8. [ ] Perspective camera, player model, collision, and jumping.
9. [ ] Survival health, hunger, hostile mobs, and combat.
10. [ ] Caves, ores, villages, strongholds, and portal structures.
11. [ ] Neighbor-aware chunk streaming with a strict memory budget.
12. [ ] Save/load system.
13. [ ] Performance profiling and testing on real PS2 hardware.

## Memory constraints

The PS2 has 32 MB of main RAM and 4 MB of embedded graphics memory. The intended world is procedurally addressable, but only a bounded set of nearby chunks and their render data should be resident at a time. Infinite world coordinates do not mean infinite memory.

## Project layout

```text
src/main.c       PS2 entry point, controller input, and game-mode handling
src/world.h      Chunk, block definitions, and block editing
src/world.c      Procedural generation and safe block read/write helpers
src/mesh.h       Visible-face interface
src/mesh.c       Neighbor checks and visible-face extraction
src/player.h     Player, 36-slot inventory, and hotbar definitions
src/player.c     Grid movement, inventory stacks, and block editing
src/renderer.h   gsKit renderer interface
src/renderer.c   GS initialization and isometric voxel drawing
Makefile         PS2SDK + gsKit build rules
```

## Assets and licensing

All project code and assets should be original. Do not add Minecraft source code, textures, sounds, logos, or other proprietary Mojang assets. The game may use an original voxel visual style.
