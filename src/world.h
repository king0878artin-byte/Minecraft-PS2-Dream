#ifndef DREAM_WORLD_H
#define DREAM_WORLD_H

#include <tamtypes.h>

#define CHUNK_SIZE_X 16
#define CHUNK_SIZE_Y 32
#define CHUNK_SIZE_Z 16
#define CHUNK_VOLUME (CHUNK_SIZE_X * CHUNK_SIZE_Y * CHUNK_SIZE_Z)
#define WORLD_CACHE_SIDE 5
#define WORLD_CACHE_RADIUS (WORLD_CACHE_SIDE / 2)
#define WORLD_CACHE_COUNT (WORLD_CACHE_SIDE * WORLD_CACHE_SIDE)

enum BlockId {
    BLOCK_AIR = 0, BLOCK_GRASS, BLOCK_DIRT, BLOCK_STONE,
    BLOCK_COAL_ORE, BLOCK_IRON_ORE, BLOCK_GOLD_ORE, BLOCK_DIAMOND_ORE,
    BLOCK_WOOD, BLOCK_LEAVES, BLOCK_PLANKS, BLOCK_SAND, BLOCK_BEDROCK,
    BLOCK_COUNT
};

typedef struct {
    s32 chunk_x;
    s32 chunk_z;
    u8 blocks[CHUNK_VOLUME];
    u8 visible_faces[CHUNK_VOLUME]; /* six face bits, rebuilt only after edits */
    u8 dirty; /* modified blocks must reach USB storage before eviction */
} Chunk;

typedef struct {
    Chunk chunks[WORLD_CACHE_COUNT];
    s32 center_chunk_x;
    s32 center_chunk_z;
    u8 initialized;
} World;

void chunk_generate(Chunk *chunk, s32 chunk_x, s32 chunk_z);
u8 chunk_get_block(const Chunk *chunk, int x, int y, int z);
int chunk_set_block(Chunk *chunk, int x, int y, int z, u8 block);
int chunk_find_top_block(const Chunk *chunk, int x, int z);
void world_init(World *world, s32 center_chunk_x, s32 center_chunk_z);
int world_update_center(World *world, s32 center_chunk_x, s32 center_chunk_z);
Chunk *world_find_chunk(World *world, s32 chunk_x, s32 chunk_z);
const Chunk *world_find_chunk_const(const World *world, s32 chunk_x, s32 chunk_z);
u8 world_get_block(const World *world, s32 world_x, int y, s32 world_z);
int world_set_block(World *world, s32 world_x, int y, s32 world_z, u8 block);
int world_find_top_block(const World *world, s32 world_x, s32 world_z);
void world_rebuild_visibility(World *world);

#endif
