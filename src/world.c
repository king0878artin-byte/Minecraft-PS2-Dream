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

static u32 voxel_hash(s32 world_x, int y, s32 world_z)
{
    return mix_hash((u32)world_x * 0x9e3779b9U ^
                    (u32)y * 0x85ebca6bU ^
                    (u32)world_z * 0xc2b2ae35U ^
                    0x51ED270BU);
}

static int block_index(int x, int y, int z)
{
    return y * CHUNK_SIZE_X * CHUNK_SIZE_Z + z * CHUNK_SIZE_X + x;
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
        block >= BLOCK_COUNT) return 0;

    chunk->blocks[block_index(x, y, z)] = block;
    return 1;
}

int chunk_find_top_block(const Chunk *chunk, int x, int z)
{
    int y;

    if (x < 0 || x >= CHUNK_SIZE_X || z < 0 || z >= CHUNK_SIZE_Z) {
        return -1;
    }

    for (y = CHUNK_SIZE_Y - 1; y >= 0; --y) {
        if (chunk_get_block(chunk, x, y, z) != BLOCK_AIR) return y;
    }

    return -1;
}

static void generate_tree(Chunk *chunk, int x, int z)
{
    int ground = chunk_find_top_block(chunk, x, z);
    int y;
    int dx, dz;

    if (ground < 1 || ground + 5 >= CHUNK_SIZE_Y) return;
    if (chunk_get_block(chunk, x, ground, z) != BLOCK_GRASS) return;

    for (y = 1; y <= 3; ++y) {
        chunk_set_block(chunk, x, ground + y, z, BLOCK_WOOD);
    }

    for (dz = -2; dz <= 2; ++dz) {
        for (dx = -2; dx <= 2; ++dx) {
            int distance = dx * dx + dz * dz;
            int leaf_y = ground + 3;

            if (distance > 5) continue;
            if (chunk_get_block(chunk, x + dx, leaf_y, z + dz) == BLOCK_AIR) {
                chunk_set_block(chunk, x + dx, leaf_y, z + dz, BLOCK_LEAVES);
            }
            if (distance <= 2 &&
                chunk_get_block(chunk, x + dx, leaf_y + 1, z + dz) == BLOCK_AIR) {
                chunk_set_block(chunk, x + dx, leaf_y + 1, z + dz, BLOCK_LEAVES);
            }
        }
    }
    if (chunk_get_block(chunk, x, ground + 5, z) == BLOCK_AIR) {
        chunk_set_block(chunk, x, ground + 5, z, BLOCK_LEAVES);
    }
}

static void generate_village_house(Chunk *chunk, int start_x, int start_z)
{
    int x, y, z;
    int base_y = chunk_find_top_block(chunk, start_x + 2, start_z + 2);

    if (base_y < 1 || base_y + 5 >= CHUNK_SIZE_Y) return;

    /* Flatten a compact 5x5 plot before building the original wooden hut. */
    for (z = start_z; z < start_z + 5; ++z) {
        for (x = start_x; x < start_x + 5; ++x) {
            int top = chunk_find_top_block(chunk, x, z);
            for (y = top + 1; y < CHUNK_SIZE_Y; ++y) {
                chunk_set_block(chunk, x, y, z, BLOCK_AIR);
            }
            for (y = 1; y < base_y; ++y) {
                if (chunk_get_block(chunk, x, y, z) == BLOCK_AIR) {
                    chunk_set_block(chunk, x, y, z, BLOCK_DIRT);
                }
            }
            chunk_set_block(chunk, x, base_y, z, BLOCK_DIRT);
        }
    }

    /* Floor. */
    for (z = start_z + 1; z <= start_z + 3; ++z) {
        for (x = start_x + 1; x <= start_x + 3; ++x) {
            chunk_set_block(chunk, x, base_y + 1, z, BLOCK_PLANKS);
        }
    }

    /* Walls, with a simple doorway on the front wall. */
    for (y = base_y + 2; y <= base_y + 3; ++y) {
        for (x = start_x; x <= start_x + 4; ++x) {
            if (!(x == start_x + 2 && y == base_y + 2)) {
                chunk_set_block(chunk, x, y, start_z, BLOCK_WOOD);
            }
            chunk_set_block(chunk, x, y, start_z + 4, BLOCK_WOOD);
        }
        for (z = start_z + 1; z < start_z + 4; ++z) {
            chunk_set_block(chunk, start_x, y, z, BLOCK_WOOD);
            chunk_set_block(chunk, start_x + 4, y, z, BLOCK_WOOD);
        }
    }

    /* Flat roof keeps the structure cheap to render on PS2. */
    for (z = start_z; z <= start_z + 4; ++z) {
        for (x = start_x; x <= start_x + 4; ++x) {
            chunk_set_block(chunk, x, base_y + 4, z, BLOCK_PLANKS);
        }
    }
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
            u32 surface_hash = column_hash(world_x, world_z);
            int height = 7 + (int)(surface_hash & 7U);
            int sandy = ((surface_hash >> 8) % 23U) == 0U;

            for (y = 0; y < CHUNK_SIZE_Y; ++y) {
                u8 block = BLOCK_AIR;

                if (y == 0) {
                    block = BLOCK_BEDROCK;
                } else if (y < height - 3) {
                    u32 ore_hash = voxel_hash(world_x, y, world_z);
                    u32 ore_roll = ore_hash % 10000U;
                    u32 cave_roll = voxel_hash(world_x / 2, y / 2, world_z / 2) & 255U;

                    block = BLOCK_STONE;

                    /* Small deterministic cave pockets, kept away from the surface. */
                    if (y >= 3 && y < height - 4 && cave_roll < 34U) {
                        block = BLOCK_AIR;
                    } else if (y < 9 && ore_roll < 8U) {
                        block = BLOCK_DIAMOND_ORE;
                    } else if (y < 13 && ore_roll < 38U) {
                        block = BLOCK_GOLD_ORE;
                    } else if (y < 21 && ore_roll < 145U) {
                        block = BLOCK_IRON_ORE;
                    } else if (ore_roll < 390U) {
                        block = BLOCK_COAL_ORE;
                    }
                } else if (y < height) {
                    block = sandy ? BLOCK_SAND : BLOCK_DIRT;
                } else if (y == height) {
                    block = sandy ? BLOCK_SAND : BLOCK_GRASS;
                }

                chunk->blocks[block_index(x, y, z)] = block;
            }
        }
    }

    /* Deterministic trees: no runtime random-number generator is required. */
    for (z = 2; z < CHUNK_SIZE_Z - 2; ++z) {
        for (x = 2; x < CHUNK_SIZE_X - 2; ++x) {
            s32 world_x = chunk_x * CHUNK_SIZE_X + x;
            s32 world_z = chunk_z * CHUNK_SIZE_Z + z;
            if ((column_hash(world_x, world_z) & 63U) == 7U) {
                generate_tree(chunk, x, z);
            }
        }
    }

    /* A tiny original starter settlement demonstrates structure generation. */
    if (chunk_x == 0 && chunk_z == 0) {
        generate_village_house(chunk, 2, 2);
        generate_village_house(chunk, 9, 2);
    }
}
