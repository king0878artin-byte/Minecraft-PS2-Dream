#include "world.h"

static u32 mix_hash(u32 value)
{
    value ^= value >> 16;
    value *= 0x7feb352dU;
    value ^= value >> 15;
    value *= 0x846ca68bU;
    value ^= value >> 16;
    return value;
}

static u32 column_hash(s32 world_x, s32 world_z)
{
    u32 x = (u32)world_x;
    u32 z = (u32)world_z;
    return mix_hash(x * 0x9e3779b9U ^ z * 0x85ebca6bU ^ 0xD3A5C79BU);
}

static int block_index(int x, int y, int z)
{
    return y * CHUNK_SIZE_X * CHUNK_SIZE_Z + z * CHUNK_SIZE_X + x;
}

void chunk_generate(Chunk *chunk, s32 chunk_x, s32 chunk_z)
{
    int x, y, z;

    chunk->chunk_x = chunk_x;
    chunk->chunk_z = chunk_z;

    for (z = 0; z < CHUNK_SIZE_Z; ++z) {
        for (x = 0; x < CHUNK_SIZE_X; ++x) {
            s32 world_x = chunk_x * CHUNK_SIZE_X + x;
            s32 world_z = chunk_z * CHUNK_SIZE_Z + z;
            int height = 7 + (int)(column_hash(world_x, world_z) & 7U);

            for (y = 0; y < CHUNK_SIZE_Y; ++y) {
                u8 block = BLOCK_AIR;

                if (y == 0 || y < height - 3) block = BLOCK_STONE;
                else if (y < height) block = BLOCK_DIRT;
                else if (y == height) block = BLOCK_GRASS;

                chunk->blocks[block_index(x, y, z)] = block;
            }
        }
    }
}

u8 chunk_get_block(const Chunk *chunk, int x, int y, int z)
{
    if (x < 0 || x >= CHUNK_SIZE_X ||
        y < 0 || y >= CHUNK_SIZE_Y ||
        z < 0 || z >= CHUNK_SIZE_Z) return BLOCK_AIR;

    return chunk->blocks[block_index(x, y, z)];
}

int chunk_set_block(Chunk *chunk, int x, int y, int z, u8 block)
{
    if (x < 0 || x >= CHUNK_SIZE_X ||
        y < 0 || y >= CHUNK_SIZE_Y ||
        z < 0 || z >= CHUNK_SIZE_Z ||
        block > BLOCK_STONE) return 0;

    chunk->blocks[block_index(x, y, z)] = block;
    return 1;
}

int chunk_find_top_block(const Chunk *chunk, int x, int z)
{
    int y;

    for (y = CHUNK_SIZE_Y - 1; y >= 0; --y) {
        if (chunk_get_block(chunk, x, y, z) != BLOCK_AIR) return y;
    }

    return -1;
}
