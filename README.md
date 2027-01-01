# Minecraft PS2 – Dream Edition

An original voxel sandbox project targeting real PlayStation 2 hardware. This is not an official Minecraft port and contains no Mojang-owned game assets.

## Current implementation

**Milestone 11 – render visibility and performance pass**

- PS2SDK homebrew project and ELF build target.
- DualShock 2 polling through `libpad`.
- Deterministic 16 × 32 × 16 voxel chunks, with a fixed 3 × 3 cache (nine chunks / 72 KiB of block IDs).
- Grass, dirt, stone, coal, iron, gold, diamond, wood, leaves, planks, sand, and bedrock blocks.
- Deterministic underground cave pockets and depth-based ore generation.
- Procedural trees and two small original wooden starter houses in the origin chunk.
- Visible-face extraction with cached neighboring-chunk lookups.
- View-distance and view-cone filtering before face submission.
- Back-face filtering and voxel-ray occlusion checks so surfaces hidden behind opaque blocks are not sent to the renderer; leaves remain transparent to the ray test.
- Flat block colors: no dynamic shadows, dust particles, or particle effects are part of the renderer.
- Four-direction facing and a five-block target scan.
- L1 mines the targeted block; R1 places the selected block above it.
- Nine-slot hotbar rendered on screen, with a selected-slot highlight and stack counts.
- Inventory panel with all 27 main-inventory slots, selection cursor, and item swapping with the selected hotbar cell.
- Survival starts with an empty inventory. Breaking a block collects its type; placing consumes the selected stack.
- Creative placement does not consume inventory and can place dirt when the selected slot is empty.
- Returning to spawn with Start preserves the inventory.
- Player coordinates are world coordinates; crossing chunk borders updates a reusable nine-chunk cache.
- Nearby chunks are rendered together; chunks outside the active 3 × 3 area are released and regenerated deterministically when needed.
- Mesh generation checks neighboring loaded chunks, so solid blocks on chunk edges no longer emit internal faces.
- Negative world coordinates use floor-based chunk mapping.

The active world is a bounded 3 × 3 chunk window, not an infinitely stored world. The display is still isometric and movement is still grid-based. The new view filter currently uses a conservative isometric camera direction; a true first-person perspective camera, smooth analog movement, two-controller input, and split-screen rendering are not implemented yet. Unloaded neighbors at the outer edge of the 3 × 3 cache are still treated as air; persistent edits and background chunk generation are not implemented. This is a foundation, not yet a full Minecraft-equivalent feature set.

## Controls

- D-pad: move across the terrain and set facing direction.
- L1: break a block in front of the player, up to five blocks away.
- R1: place the selected hotbar block above the targeted block.
- L2 / R2: select the previous / next hotbar slot.
- Triangle: open or close the inventory.
- While inventory is open, D-pad moves the inventory cursor.
- Cross: swap the cursor slot with the selected hotbar slot.
- Select: toggle Survival / Creative.
- Start: return to the spawn tile without deleting items.

## Build requirements

- A configured PS2SDK / PS2Toolchain installation.
- gsKit and dmaKit installed under `$(PS2DEV)/gsKit`.
- `PS2SDK` and `PS2DEV` environment variables set.

The Makefile adds the gsKit include and library paths and links `-lgskit -ldmakit -ldebug -lpad`.

Build from the repository root:

```sh
make
```

Expected output: `build/MinecraftPS2Dream.elf`.

This repository update has not been compiled against a local PS2SDK/gsKit installation or tested on a physical console. The HUD uses gsKit's sprite primitive; the exact toolchain version still needs a compile test.

## Current limitations

- Nine chunks are cached at once; no save/load, distant-world persistence, or background generation yet.
- Chunk regeneration happens synchronously when crossing a chunk boundary and may cause a frame-time spike.
- Cave pockets and ores are generated, but there is no tunnel navigation or mining tool system.
- Starter houses are simple procedural structures, not a complete village simulation.
- No mobs, health, hunger, crafting, furnaces, redstone, water/lava simulation, portals, Nether, or End yet.
- No save/load system.
- No perspective camera or player model. Targeting currently checks four horizontal directions and a small vertical band; it is not a full 3D camera raycast.
- Ray-based occlusion checks reduce hidden-face submissions, but their CPU cost must be profiled on a real PS2; distance and view-cone rejection run first to limit the number of rays.
- The new culling code has host logic tests; PS2SDK compilation and physical-console performance have not been verified.
- A 60 Hz loop target is not a verified 60 FPS result.

## Memory constraints and performance strategy

The PS2 has 32 MB of main RAM and 4 MB of embedded graphics memory. The current chunk stores 8,192 bytes of block IDs. The renderer caches adjacent chunk pointers for each mesh pass rather than searching the nine-chunk cache for every voxel neighbor. It rejects distant chunks and blocks outside the view cone, omits back-facing surfaces, and tests candidate face rays against opaque voxels. Future world expansion must use a bounded chunk cache, rebuild meshes only when edits occur, and keep entity counts controlled. Procedurally addressable coordinates do not mean the entire world stays in RAM.

## Roadmap

1. [x] Project foundation and controller polling.
2. [x] Deterministic chunk generation and visible-face extraction.
3. [x] Graphics initialization and an isometric colored voxel scene.
4. [x] Basic grid movement and terrain-height following.
5. [x] Basic block placement/removal and Survival/Creative toggle.
6. [x] 36-slot inventory data model and nine-slot hotbar selection.
7. [x] Visible hotbar/inventory UI, stack counts, slot cursor, and item swapping.
8. [x] Deterministic cave pockets, ores, trees, and starter house generation.
9. [x] Jumping and basic gravity update.
10. [x] Four-direction block targeting and targeted mining/placement.
11. [ ] True first-person perspective camera, smooth analog movement, and camera-based 3D targeting.
12. [ ] Two players on one PS2, separate controllers, split-screen viewports, and independent inventories.
13. [ ] Survival health, hunger, hostile mobs, and combat.
14. [ ] Larger villages, strongholds, and portal structures.
13. [x] Bounded 3 × 3 chunk cache and world-coordinate movement.
14. [x] Neighbor-aware mesh culling across loaded chunk boundaries.\n15. [ ] Gradual chunk generation and outer-cache boundary handling.
16. [ ] Save/load system.
17. [ ] Nether/End-style dimensions and additional systems.
18. [ ] Performance profiling and testing on real PS2 hardware.

## Project layout

```text
src/main.c       PS2 entry point, controller input, and game-mode handling
src/world.h      Chunk and block definitions
src/world.c      Terrain generation and bounded chunk-cache management
src/mesh.h       Visible-face interface
src/mesh.c       Neighbor checks and visible-face extraction
src/player.h     Player, 36-slot inventory, and hotbar definitions
src/player.c     Grid movement, inventory stacks, and block editing
src/renderer.h   gsKit renderer interface
src/renderer.c   Isometric voxel scene and inventory HUD
Makefile         PS2SDK + gsKit build rules
```

## Assets and licensing

All project code and assets should be original. Do not add Minecraft source code, textures, sounds, logos, or other proprietary Mojang assets. The game may use an original voxel visual style.
