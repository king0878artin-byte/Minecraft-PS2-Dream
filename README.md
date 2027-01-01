# Minecraft PS2 – Dream Edition

An original block-world prototype for real PlayStation 2 hardware. This project is **not** an official Minecraft port and does not include Mojang-owned game assets.

## Current status

**Milestone 0 – project foundation**
- PS2SDK homebrew project layout
- DualShock 2 polling through `libpad`
- Minimal on-screen debug output through PS2SDK `libdebug`
- ELF build target

The first milestone deliberately focuses on a reliable bootable controller test. 3D rendering, terrain chunks, textures, saving, and procedural world streaming are planned follow-up milestones; they are not implemented yet.

## Requirements

- A working PS2SDK toolchain (`mips64r5900el-ps2-elf` toolchain and PS2SDK libraries)
- `PS2SDK` environment variable pointing to the PS2SDK installation
- A PlayStation 2 and a way to launch homebrew, such as Free McBoot with uLaunchELF or OPL

## Build

From the repository root, with PS2SDK configured:

```sh
make
```

This should produce `build/MinecraftPS2Dream.elf` (depending on the PS2SDK installation's standard sample make rules).

## Controls (foundation test)

- D-pad: detected and shown in the debug status
- Cross / Circle / Square / Triangle: detected and shown in the debug status
- Start: detected and shown in the debug status

Buttons are read as active-low bits by `libpad`.

## Hardware design targets

The PS2 has very limited main and graphics memory. The intended world is procedurally addressable by coordinates, but only nearby chunks will be resident at a time. Initial targets are a small view distance, compact vertex data, hidden-face removal, and original low-resolution textures. Infinite coordinates do not mean infinite data is kept in memory.

## Legal / asset note

All code and original assets in this repository should be created for this project. Do not copy Minecraft source code, textures, sounds, names/logos, or other proprietary assets. The visual direction can be an original voxel sandbox inspired by the general block-building genre.

## Roadmap

1. Boot and controller input smoke test.
2. Graphics initialization and a simple 3D test scene.
3. Player movement and first-person camera.
4. Small chunk mesh with face culling.
5. Procedural chunk generation and bounded streaming.
6. Original texture atlas and basic block interaction.
7. Save/load prototype and real-hardware performance testing.

## Project structure

```text
src/main.c       PS2 entry point and controller smoke test
Makefile         PS2SDK build rules
```
