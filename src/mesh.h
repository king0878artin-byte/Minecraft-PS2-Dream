#ifndef DREAM_MESH_H
#define DREAM_MESH_H

#include "world.h"

typedef struct {
    u8 x;
    u8 y;
    u8 z;
    u8 direction;
    u8 block;
} VoxelFace;

typedef void (*VoxelFaceCallback)(const VoxelFace *face, void *user_data);

/* Emits only faces adjacent to air. Returns the number of emitted faces. */
u32 chunk_build_visible_faces(
    const Chunk *chunk,
    VoxelFaceCallback callback,
    void *user_data
);

#endif
