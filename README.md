# Minecraft PS2 – Dream Edition

An original voxel sandbox project targeting real PlayStation 2 hardware. This is not an official Minecraft port and contains no Mojang-owned game assets.

## Current implementation

**Milestone 15 – USB chunk persistence foundation and in-game Cheats toggle**

- PS2SDK homebrew project and ELF build target.
- DualShock 2 polling through `libpad`, with independent input state for controller ports 0 and 1.
- Deterministic 16 × 32 × 16 voxel chunks, with a fixed 5 × 5 RAM cache (25 chunks / 200 KiB of block IDs plus 200 KiB of cached face masks); modified chunks are stored individually on the USB drive and reloaded when they return to the active cache.
- Grass, dirt, stone, coal, iron, gold, diamond, wood, leaves, planks, sand, and bedrock blocks.
- Deterministic underground cave pockets and depth-based ore generation.
- Procedural trees and two small original wooden starter houses in the origin chunk.
- Visible-face masks are cached per voxel, rebuilt when the active chunk set changes, and updated only around the edited block when placing or mining; neighboring chunks are resolved once per chunk during a cache rebuild.
- View-distance and view-cone filtering before face submission.
- Back-face filtering and voxel-ray occlusion checks so surfaces hidden behind opaque blocks are not sent to the renderer; leaves remain transparent to the ray test.
- First-person perspective camera with independent yaw/pitch per player and smooth left-stick movement / right-stick looking; both DualShock 2 pads are explicitly placed in analog mode.
- Local two-player support using two DualShock 2 ports, with automatic single-player fallback when controller 2 is absent.
- Side-by-side split-screen using GS scissor rectangles; each viewport has its own crosshair, hotbar, and optional inventory panel.
- Opening one player's inventory does not pause the other player's movement or simulation.
- Flat block colors only; no dynamic shadows, dust particles, weather particles, or other decorative particle effects.
- Five-block camera ray targeting for mining and block placement.
- L1 mines the block hit by the camera ray; R1 places in the last empty voxel before the hit block.
- Nine-slot hotbar rendered on screen, with a selected-slot highlight and stack counts.
- Inventory panel with all 27 main-inventory slots, selection cursor, and item swapping with the selected hotbar cell.
- Survival starts with an empty inventory. Breaking a block collects its type; placing consumes the selected stack.
- Creative placement does not consume inventory and can place dirt when the selected slot is empty.
- Returning to spawn with Start preserves the inventory.
- Player coordinates are world coordinates with smooth sub-block positions; the shared 5 × 5 chunk cache is centered between both active players.
- Nearby chunks are rendered together; chunks outside the active 5 × 5 area are released and regenerated deterministically when needed.
- Mesh generation checks neighboring loaded chunks, so solid blocks on chunk edges no longer emit internal faces.
- Negative world coordinates use floor-based chunk mapping.

The active RAM window remains 5 × 5 chunks, but modified chunks are now written to separate files under mass:/DREAM/WORLDS/W00 and loaded again when the player returns to those coordinates. This allows the horizontal world to grow beyond the RAM cache, subject to available USB space and the PS2 file-system driver. Two players share one world; their positions, camera angles, hotbars, and inventories are separate. Controller 2 is detected at startup but remains unjoined until player 1 presses Start. This is still a PS2-scale voxel sandbox foundation, not a full Minecraft PC equivalent.

## Controls

**At the USB world-selection screen:** D-pad selects a world; Cross / Start loads it; Triangle creates a world; Select switches the mode for the next new world; Square starts delete confirmation; Cross confirms deletion and Circle cancels.


- Left stick: move smoothly relative to the camera direction.
- Right stick: turn the first-person camera and adjust pitch.
- L1: mine the block in the crosshair, up to five blocks away.
- R1: place the selected block against the targeted surface.
- L2 / R2: select the previous / next hotbar slot.
- Triangle: open or close the inventory.
- While inventory is open, D-pad moves that player's inventory cursor; the other player keeps playing.
- Cross: add the highlighted character in the name editor, or swap inventory slots while inventory is open.
- Square: delete the last character while editing a name.
- R3: activate the selected inventory slot swap; right stick moves the inventory selection cursor.
- L3: open or close the current player's independent in-game menu.
- While the menu is open, the right stick moves that player's on-screen pointer and R3 clicks.
- The menu has Resume, Settings, and Save World. Save World flushes modified chunks to the active USB world. Settings includes a per-player Cheats toggle; when enabled, Select can switch that player's Survival / Creative mode.
- Select: toggle Survival / Creative.
- Start (player 1): invite controller 2 into the current map; Start in the name editor confirms the profile.

## Build requirements

- A configured PS2SDK / PS2Toolchain installation.
- gsKit and dmaKit installed under `$(PS2DEV)/gsKit`.
- `PS2SDK` and `PS2DEV` environment variables set.

The Makefile adds the gsKit include and library paths and links `-lgskit -ldmakit -ldebug -lpad -lmc -lm`. Player-name profiles still use `mc0:/DREAMPRF.DAT`; world chunks use the USB `mass:` filesystem.

Build from the repository root:

```sh
make
```

Expected output: `build/MinecraftPS2Dream.elf`.

The host logic tests cover world generation, streaming, inventory, camera movement, view filtering, and ray occlusion. The PS2-specific `main.c`, `renderer.c`, and memory-card profile code have not yet been compiled against a local PS2SDK/gsKit installation or tested on a physical console. Two-controller detection, scissor-based split-screen, memory-card save behavior, and the GS depth behavior therefore still require an actual PS2 build and hardware test.

## USB storage notes

- The game expects uLaunchELF to have exposed the flash drive as `mass:` when the ELF starts. The code creates `mass:/DREAM/WORLDS/` and uses one file per modified chunk. If the drive is not mounted or writes are unsupported, world persistence is unavailable and the game reports a temporary session in its debug text.
- FAT32 supports the selected path layout, but PS2 USB write support depends on the IOP mass-storage driver and the flash drive. Back up important USB files before testing.
- The startup map manager lists ten numbered world slots. D-pad selects a saved world, Cross or Start loads it, Triangle creates a new Survival/Creative world, and Square opens a delete confirmation (Cross confirms, Circle cancels). New worlds receive default names such as `WORLD 01`.

## Current limitations

- The map manager currently assigns default names; an on-screen world renaming keyboard is not implemented yet.
- Chunk regeneration happens synchronously when crossing a chunk boundary and may cause a frame-time spike.
- Cave pockets and ores are generated, but there is no tunnel navigation or mining tool system.
- Starter houses are simple procedural structures, not a complete village simulation.
- No mobs, health, hunger, crafting, furnaces, redstone, water/lava simulation, portals, Nether, or End yet.
- USB chunk files preserve edited terrain across cache eviction. Player positions, inventories, and game settings are not yet stored with each world. A world-selection screen and delete confirmation are still pending.
- There is no animated player body model yet. Camera targeting uses sampled voxel rays; sub-voxel collision is still simplified.
- The current menu is an in-game overlay, not a title screen or full graphical settings suite; audio, resolution, and video options are not implemented.
- Ray-based occlusion checks reduce hidden-face submissions, but their CPU cost must be profiled on a real PS2; distance and view-cone rejection run first to limit the number of rays.
- The new culling code has host logic tests; PS2SDK compilation and physical-console performance have not been verified.
- A 60 Hz loop target is not a verified 60 FPS result.

## Memory constraints and performance strategy

The PS2 has 32 MB of main RAM and 4 MB of embedded graphics memory. The 25-chunk active cache stores 204,800 bytes (about 200 KiB) of block IDs plus another 204,800 bytes for cached visible-face masks (about 400 KiB total). Face masks are built once after chunk streaming and updated locally when blocks change, so the renderer does not re-check six neighbors for every voxel every frame. The view pass rejects distant chunks and blocks outside the view cone, omits back-facing surfaces, and tests candidate face rays against opaque voxels. Future world expansion must keep the chunk cache bounded, rebuild meshes only when edits occur, and keep entity counts controlled. Split-screen renders the scene twice, so the view distance is intentionally conservative and real-console profiling is required. Procedurally addressable coordinates do not mean the entire world stays in RAM.

## Roadmap

1. [x] Project foundation and DualShock 2 polling.
2. [x] Deterministic chunk generation and visible-face extraction.
3. [x] Graphics initialization and a flat-color perspective voxel renderer.
4. [x] First-person camera, smooth analog movement, and camera look.
5. [x] Block placement/removal and Survival/Creative toggle.
6. [x] 36-slot inventory data model and nine-slot hotbar.
7. [x] Visible hotbar/inventory UI, stack counts, and item swapping.
8. [x] Caves, ores, trees, and starter-house generation.
9. [x] Jumping and basic gravity update.
10. [x] Five-block camera ray targeting and targeted mining/placement.
11. [x] Cached visible-face masks and chunk-boundary face culling; block edits refresh only nearby masks.
12. [x] Distance, view-cone, back-face, and opaque-wall ray culling.
13. [x] Two local players, two controller ports, side-by-side split-screen, and independent inventories.
14. [x] Shared bounded 5 × 5 chunk area for both players and cached per-voxel face masks.
15. [ ] Survival health, hunger, hostile mobs, and combat.
16. [ ] Larger villages, strongholds, and portal structures.
17. [ ] Gradual chunk generation and outer-cache boundary handling.
18. [x] Persistent two-player name profiles on memory card.
19. [x] Independent per-player in-game menu, analog pointer, R3 click, and camera-sensitivity setting.
20. [x] Save/load the active 5 × 5 chunk cache, player states, inventories, and game modes.
19. [ ] Nether/End-style dimensions and additional systems.
20. [ ] Performance profiling and testing on real PS2 hardware.

## Project layout

```text
src/main.c       PS2 entry point, controller input, and game-mode handling
src/world.h      Chunk and block definitions
src/world.c      Terrain generation, bounded chunk cache, and incremental face-mask updates
src/mesh.h       Visible-face interface
src/mesh.c       Cached face-mask rendering, view filtering, and wall-occlusion tests
src/player.h     Player, 36-slot inventory, and hotbar definitions
src/player.c     First-person movement, camera rays, inventory stacks, and block editing
src/map_storage.c  FAT32 USB world catalog and per-chunk save/load
src/renderer.h   gsKit renderer interface
src/renderer.c   Perspective first-person renderer, split-screen viewports, and per-player HUD
Makefile         PS2SDK + gsKit build rules
```

## Assets and licensing

All project code and assets should be original. Do not add Minecraft source code, textures, sounds, logos, or other proprietary Mojang assets. The game may use an original voxel visual style.


## Player profiles and local join flow

- The profile backend stores two fixed-length player names in `mc0:/DREAMPRF.DAT` on the first memory card. World data is separate and goes to `mass:/DREAM/WORLDS/`.
- The save file includes a version marker and checksum; invalid or incomplete data is rejected instead of being treated as a valid profile.
- Player 1 is prompted for a name on first launch. Player 1 can press Start while controller 2 is connected to invite player 2. Player 2 is only added to the split-screen session after that join request.
- Each controller owns its own name-entry state. D-pad selects a character, Cross appends it, Square deletes the last character, and Start confirms and saves the name.
- In the inventory, the right stick moves the slot cursor and R3 activates the selected-slot swap. In normal gameplay, the right stick remains the camera control.
- L3 opens a per-player pause/settings panel. Its pointer is controlled by that player's right stick and clicked with R3. Resume closes only that player's menu; Settings adjusts camera sensitivity and toggles Cheats independently. When Cheats is on, Select switches that player's Survival / Creative mode.
- If the memory card cannot be initialized or written, the game continues for the current session, but the name will not survive a power cycle.

**Important implementation note:** the profile file I/O and join/name-entry state are implemented in source, but the custom on-screen name-entry keyboard and mouse cursor are still pending. Until that renderer work is added, the current source state should be treated as an in-progress milestone, not a finished playable UI.
