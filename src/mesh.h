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

/* Camera-space filtering used by the renderer. Forward should be normalized. */
typedef struct {
    float x;
    float y;
    float z;
    float forward_x;
    float forward_y;
    float forward_z;
    float max_distance;
    float cos_half_fov;
    u8 occlusion_culling;
} VoxelView;

/* A short voxel ray test. Leaves are treated as transparent. */
int world_ray_is_occluded(
    const World *world,
    float start_x, float start_y, float start_z,
    float end_x, float end_y, float end_z
);

/* Legacy extraction; all chunk-edge faces are treated as exposed. */
u32 chunk_build_visible_faces(
    const Chunk *chunk,
    VoxelFaceCallback callback,
    void *user_data
);

/* World-aware extraction with cached neighbor-chunk lookups. */
u32 world_build_visible_faces(
    const World *world,
    const Chunk *chunk,
    VoxelFaceCallback callback,
    void *user_data
);

/* Adds distance, view-cone, back-face and optional wall-occlusion culling. */
u32 world_build_visible_faces_view(
    const World *world,
    const Chunk *chunk,
    const VoxelView *view,
    VoxelFaceCallback callback,
    void *user_data
);

#endif
