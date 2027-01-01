#ifndef DREAM_WORLD_H
#define DREAM_WORLD_H

#include <tamtypes.h>

#define CHUNK_SIZE_X 16
#define CHUNK_SIZE_Y 32
#define CHUNK_SIZE_Z 16
#define CHUNK_VOLUME (CHUNK_SIZE_X * CHUNK_SIZE_Y * CHUNK_SIZE_Z)

enum BlockId {
    BLOCK_AIR = 0,
    BLOCK_GRASS,
    BLOCK_DIRT,
    BLOCK_STONE,
    BLOCK_COAL_ORE,
    BLOCK_IRON_ORE,
    BLOCK_GOLD_ORE,
    BLOCK_DIAMOND_ORE,
    BLOCK_WOOD,
    BLOCK_LEAVES,
    BLOCK_PLANKS,
    BLOCK_SAND,
    BLOCK_BEDROCK,
    BLOCK_COUNT
};

typedef struct {
    s32 chunk_x;
    s32 chunk_z;
    u8 blocks[CHUNK_VOLUME];
} Chunk;

void chunk_generate(Chunk *chunk, s32 chunk_x, s32 chunk_z);
u8 chunk_get_block(const Chunk *chunk, int x, int y, int z);
int chunk_set_block(Chunk *chunk, int x, int y, int z, u8 block);
int chunk_find_top_block(const Chunk *chunk, int x, int z);

#endif
