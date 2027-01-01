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

/* Legacy local-chunk extraction; out-of-chunk neighbors are treated as air. */
u32 chunk_build_visible_faces(
    const Chunk *chunk,
    VoxelFaceCallback callback,
    void *user_data
);

/* World-aware extraction culls faces across loaded chunk boundaries. */
u32 world_build_visible_faces(
    const World *world,
    const Chunk *chunk,
    VoxelFaceCallback callback,
    void *user_data
);

#endif
