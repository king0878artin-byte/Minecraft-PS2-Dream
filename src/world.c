#include "world.h"
#include "map_storage.h"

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
    return mix_hash((u32)world_x * 0x9e3779b9U ^
                    (u32)world_z * 0x85ebca6bU ^ 0xD3A5C79BU);
}

static u32 voxel_hash(s32 world_x, int y, s32 world_z)
{
    return mix_hash((u32)world_x * 0x9e3779b9U ^
                    (u32)y * 0x85ebca6bU ^
                    (u32)world_z * 0xc2b2ae35U ^ 0x51ED270BU);
}

static int block_index(int x, int y, int z)
{
    return y * CHUNK_SIZE_X * CHUNK_SIZE_Z + z * CHUNK_SIZE_X + x;
}

static s32 floor_div_chunk(s32 value)
{
    if (value >= 0) return value / CHUNK_SIZE_X;
    return -(((-value) + CHUNK_SIZE_X - 1) / CHUNK_SIZE_X);
}


static const s8 face_offsets[6][3] = {
    { 0,  1,  0}, { 0, -1,  0},
    { 1,  0,  0}, {-1,  0,  0},
    { 0,  0,  1}, { 0,  0, -1}
};

static int local_coord(s32 value)
{
    s32 result = value % CHUNK_SIZE_X;
    if (result < 0) result += CHUNK_SIZE_X;
    return (int)result;
}

u8 chunk_get_block(const Chunk *chunk, int x, int y, int z)
{
    if (x < 0 || x >= CHUNK_SIZE_X || y < 0 || y >= CHUNK_SIZE_Y ||
        z < 0 || z >= CHUNK_SIZE_Z) return BLOCK_AIR;
    return chunk->blocks[block_index(x, y, z)];
}

int chunk_set_block(Chunk *chunk, int x, int y, int z, u8 block)
{
    if (x < 0 || x >= CHUNK_SIZE_X || y < 0 || y >= CHUNK_SIZE_Y ||
        z < 0 || z >= CHUNK_SIZE_Z || block >= BLOCK_COUNT) return 0;
    chunk->blocks[block_index(x, y, z)] = block;
    return 1;
}

int chunk_find_top_block(const Chunk *chunk, int x, int z)
{
    int y;
    if (x < 0 || x >= CHUNK_SIZE_X || z < 0 || z >= CHUNK_SIZE_Z) return -1;
    for (y = CHUNK_SIZE_Y - 1; y >= 0; --y) {
        if (chunk_get_block(chunk, x, y, z) != BLOCK_AIR) return y;
    }
    return -1;
}

static void generate_tree(Chunk *chunk, int x, int z)
{
    int ground = chunk_find_top_block(chunk, x, z);
    int y, dx, dz;
    if (ground < 1 || ground + 5 >= CHUNK_SIZE_Y ||
        chunk_get_block(chunk, x, ground, z) != BLOCK_GRASS) return;

    for (y = 1; y <= 3; ++y) chunk_set_block(chunk, x, ground + y, z, BLOCK_WOOD);

    for (dz = -2; dz <= 2; ++dz) {
        for (dx = -2; dx <= 2; ++dx) {
            int distance = dx * dx + dz * dz;
            int leaf_y = ground + 3;
            if (distance > 5) continue;
            if (chunk_get_block(chunk, x + dx, leaf_y, z + dz) == BLOCK_AIR)
                chunk_set_block(chunk, x + dx, leaf_y, z + dz, BLOCK_LEAVES);
            if (distance <= 2 &&
                chunk_get_block(chunk, x + dx, leaf_y + 1, z + dz) == BLOCK_AIR)
                chunk_set_block(chunk, x + dx, leaf_y + 1, z + dz, BLOCK_LEAVES);
        }
    }
    if (chunk_get_block(chunk, x, ground + 5, z) == BLOCK_AIR)
        chunk_set_block(chunk, x, ground + 5, z, BLOCK_LEAVES);
}

static void generate_village_house(Chunk *chunk, int start_x, int start_z)
{
    int x, y, z;
    int base_y = chunk_find_top_block(chunk, start_x + 2, start_z + 2);
    if (base_y < 3 || base_y + 5 >= CHUNK_SIZE_Y) return;

    for (z = start_z; z < start_z + 5; ++z) {
        for (x = start_x; x < start_x + 5; ++x) {
            for (y = 1; y < CHUNK_SIZE_Y; ++y)
                chunk_set_block(chunk, x, y, z, BLOCK_AIR);
            for (y = 1; y < base_y - 2; ++y)
                chunk_set_block(chunk, x, y, z, BLOCK_STONE);
            for (y = base_y - 2; y <= base_y; ++y)
                chunk_set_block(chunk, x, y, z, BLOCK_DIRT);
        }
    }

    for (z = start_z + 1; z <= start_z + 3; ++z)
        for (x = start_x + 1; x <= start_x + 3; ++x)
            chunk_set_block(chunk, x, base_y + 1, z, BLOCK_PLANKS);

    for (y = base_y + 2; y <= base_y + 3; ++y) {
        for (x = start_x; x <= start_x + 4; ++x) {
            if (!(x == start_x + 2 && y == base_y + 2))
                chunk_set_block(chunk, x, y, start_z, BLOCK_WOOD);
            chunk_set_block(chunk, x, y, start_z + 4, BLOCK_WOOD);
        }
        for (z = start_z + 1; z < start_z + 4; ++z) {
            chunk_set_block(chunk, start_x, y, z, BLOCK_WOOD);
            chunk_set_block(chunk, start_x + 4, y, z, BLOCK_WOOD);
        }
    }
    for (z = start_z; z <= start_z + 4; ++z)
        for (x = start_x; x <= start_x + 4; ++x)
            chunk_set_block(chunk, x, base_y + 4, z, BLOCK_PLANKS);
}

void chunk_generate(Chunk *chunk, s32 chunk_x, s32 chunk_z)
{
    int x, y, z;
    chunk->chunk_x = chunk_x;
    chunk->chunk_z = chunk_z;
    chunk->dirty = 0;

    for (z = 0; z < CHUNK_SIZE_Z; ++z) {
        for (x = 0; x < CHUNK_SIZE_X; ++x) {
            s32 world_x = chunk_x * CHUNK_SIZE_X + x;
            s32 world_z = chunk_z * CHUNK_SIZE_Z + z;
            u32 surface_hash = column_hash(world_x, world_z);
            int height = 7 + (int)(surface_hash & 7U);
            int sandy = ((surface_hash >> 8) % 23U) == 0U;

            for (y = 0; y < CHUNK_SIZE_Y; ++y) {
                u8 block = BLOCK_AIR;
                if (y == 0) block = BLOCK_BEDROCK;
                else if (y < height - 3) {
                    u32 ore_roll = voxel_hash(world_x, y, world_z) % 10000U;
                    u32 cave_roll = voxel_hash(world_x / 2, y / 2, world_z / 2) & 255U;
                    block = BLOCK_STONE;
                    if (y >= 3 && y < height - 4 && cave_roll < 34U)
                        block = BLOCK_AIR;
                    else if (y < 9 && ore_roll < 8U) block = BLOCK_DIAMOND_ORE;
                    else if (y < 13 && ore_roll < 38U) block = BLOCK_GOLD_ORE;
                    else if (y < 21 && ore_roll < 145U) block = BLOCK_IRON_ORE;
                    else if (ore_roll < 390U) block = BLOCK_COAL_ORE;
                } else if (y < height) block = sandy ? BLOCK_SAND : BLOCK_DIRT;
                else if (y == height) block = sandy ? BLOCK_SAND : BLOCK_GRASS;
                chunk->blocks[block_index(x, y, z)] = block;
            }
        }
    }

    for (z = 2; z < CHUNK_SIZE_Z - 2; ++z) {
        for (x = 2; x < CHUNK_SIZE_X - 2; ++x) {
            s32 wx = chunk_x * CHUNK_SIZE_X + x;
            s32 wz = chunk_z * CHUNK_SIZE_Z + z;
            if ((column_hash(wx, wz) & 63U) == 7U) generate_tree(chunk, x, z);
        }
    }
    if (chunk_x == 0 && chunk_z == 0) {
        generate_village_house(chunk, 2, 2);
        generate_village_house(chunk, 9, 2);
    }
}

Chunk *world_find_chunk(World *world, s32 chunk_x, s32 chunk_z)
{
    int i;
    for (i = 0; i < WORLD_CACHE_COUNT; ++i)
        if (world->chunks[i].chunk_x == chunk_x &&
            world->chunks[i].chunk_z == chunk_z) return &world->chunks[i];
    return 0;
}

const Chunk *world_find_chunk_const(const World *world, s32 chunk_x, s32 chunk_z)
{
    int i;
    for (i = 0; i < WORLD_CACHE_COUNT; ++i)
        if (world->chunks[i].chunk_x == chunk_x &&
            world->chunks[i].chunk_z == chunk_z) return &world->chunks[i];
    return 0;
}


static void rebuild_one_face_mask(World *world, s32 world_x, int y, s32 world_z)
{
    s32 cx, cz;
    Chunk *chunk;
    int x, z, direction;
    u8 block, mask = 0;

    if (y < 0 || y >= CHUNK_SIZE_Y) return;

    cx = floor_div_chunk(world_x);
    cz = floor_div_chunk(world_z);
    chunk = world_find_chunk(world, cx, cz);
    if (chunk == 0) return;

    x = local_coord(world_x);
    z = local_coord(world_z);
    block = chunk_get_block(chunk, x, y, z);
    if (block == BLOCK_AIR) {
        chunk->visible_faces[block_index(x, y, z)] = 0;
        return;
    }

    for (direction = 0; direction < 6; ++direction) {
        s32 nx = world_x + face_offsets[direction][0];
        s32 nz = world_z + face_offsets[direction][2];
        int ny = y + face_offsets[direction][1];
        if (world_get_block(world, nx, ny, nz) == BLOCK_AIR)
            mask |= (u8)(1U << direction);
    }
    chunk->visible_faces[block_index(x, y, z)] = mask;
}


static u8 face_neighbor_block(
    const Chunk *chunk,
    const Chunk *positive_x,
    const Chunk *negative_x,
    const Chunk *positive_z,
    const Chunk *negative_z,
    int x, int y, int z,
    int direction)
{
    int nx = x + face_offsets[direction][0];
    int ny = y + face_offsets[direction][1];
    int nz = z + face_offsets[direction][2];

    if (ny < 0 || ny >= CHUNK_SIZE_Y) return BLOCK_AIR;
    if (nx >= 0 && nx < CHUNK_SIZE_X &&
        nz >= 0 && nz < CHUNK_SIZE_Z)
        return chunk_get_block(chunk, nx, ny, nz);
    if (nx >= CHUNK_SIZE_X && positive_x != 0)
        return chunk_get_block(positive_x, 0, ny, nz);
    if (nx < 0 && negative_x != 0)
        return chunk_get_block(negative_x, CHUNK_SIZE_X - 1, ny, nz);
    if (nz >= CHUNK_SIZE_Z && positive_z != 0)
        return chunk_get_block(positive_z, nx, ny, 0);
    if (nz < 0 && negative_z != 0)
        return chunk_get_block(negative_z, nx, ny, CHUNK_SIZE_Z - 1);
    return BLOCK_AIR;
}

static void rebuild_all_face_masks(World *world)
{
    int i, x, y, z, direction;

    /* Resolve neighbor chunks once per chunk, not once per voxel. */
    for (i = 0; i < WORLD_CACHE_COUNT; ++i) {
        Chunk *chunk = &world->chunks[i];
        const Chunk *positive_x = world_find_chunk_const(
            world, chunk->chunk_x + 1, chunk->chunk_z);
        const Chunk *negative_x = world_find_chunk_const(
            world, chunk->chunk_x - 1, chunk->chunk_z);
        const Chunk *positive_z = world_find_chunk_const(
            world, chunk->chunk_x, chunk->chunk_z + 1);
        const Chunk *negative_z = world_find_chunk_const(
            world, chunk->chunk_x, chunk->chunk_z - 1);

        for (y = 0; y < CHUNK_SIZE_Y; ++y) {
            for (z = 0; z < CHUNK_SIZE_Z; ++z) {
                for (x = 0; x < CHUNK_SIZE_X; ++x) {
                    u8 block = chunk_get_block(chunk, x, y, z);
                    u8 mask = 0;
                    if (block != BLOCK_AIR) {
                        for (direction = 0; direction < 6; ++direction) {
                            if (face_neighbor_block(chunk,
                                    positive_x, negative_x,
                                    positive_z, negative_z,
                                    x, y, z, direction) == BLOCK_AIR)
                                mask |= (u8)(1U << direction);
                        }
                    }
                    chunk->visible_faces[block_index(x, y, z)] = mask;
                }
            }
        }
    }
}

static void rebuild_near_face_masks(
    World *world, s32 world_x, int y, s32 world_z)
{
    int direction;
    rebuild_one_face_mask(world, world_x, y, world_z);
    for (direction = 0; direction < 6; ++direction) {
        rebuild_one_face_mask(world,
            world_x + face_offsets[direction][0],
            y + face_offsets[direction][1],
            world_z + face_offsets[direction][2]);
    }
}

int world_update_center(World *world, s32 center_x, s32 center_z)
{
    u8 used[WORLD_CACHE_COUNT] = {0};
    int dx, dz, i;
    int changed = 0;

    if (world->initialized && world->center_chunk_x == center_x &&
        world->center_chunk_z == center_z) return 0;

    /* Flush edited chunks before any cache slot can be recycled. */
    if (map_storage_is_ready() && !map_storage_flush(world)) return -1;

    for (dz = -WORLD_CACHE_RADIUS; dz <= WORLD_CACHE_RADIUS; ++dz) {
        for (dx = -WORLD_CACHE_RADIUS; dx <= WORLD_CACHE_RADIUS; ++dx) {
            s32 wanted_x = center_x + dx;
            s32 wanted_z = center_z + dz;
            int found = -1;

            for (i = 0; i < WORLD_CACHE_COUNT; ++i) {
                if (!used[i] && world->chunks[i].chunk_x == wanted_x &&
                    world->chunks[i].chunk_z == wanted_z) {
                    found = i;
                    break;
                }
            }
            if (found < 0) {
                for (i = 0; i < WORLD_CACHE_COUNT; ++i) {
                    if (!used[i]) { found = i; break; }
                }
                if (found >= 0) {
                    Chunk *slot = &world->chunks[found];
                    if (slot->dirty && slot->chunk_x != 0x7fffffff &&
                        map_storage_is_ready())
                        (void)map_storage_save_chunk(slot);
                    chunk_generate(slot, wanted_x, wanted_z);
                    if (map_storage_is_ready())
                        (void)map_storage_load_chunk(slot, wanted_x, wanted_z);
                    ++changed;
                }
            }
            if (found >= 0) used[found] = 1;
        }
    }

    world->center_chunk_x = center_x;
    world->center_chunk_z = center_z;
    world->initialized = 1;
    if (changed > 0) rebuild_all_face_masks(world);
    return changed;
}

void world_rebuild_visibility(World *world)
{
    if (world) rebuild_all_face_masks(world);
}

void world_init(World *world, s32 center_chunk_x, s32 center_chunk_z)
{
    int i;
    world->initialized = 0;
    for (i = 0; i < WORLD_CACHE_COUNT; ++i) {
        world->chunks[i].chunk_x = 0x7fffffff;
        world->chunks[i].chunk_z = 0x7fffffff;
        world->chunks[i].dirty = 0;
    }
    world_update_center(world, center_chunk_x, center_chunk_z);
}

u8 world_get_block(const World *world, s32 world_x, int y, s32 world_z)
{
    s32 cx, cz;
    const Chunk *chunk;
    if (y < 0 || y >= CHUNK_SIZE_Y) return BLOCK_AIR;
    cx = floor_div_chunk(world_x);
    cz = floor_div_chunk(world_z);
    chunk = world_find_chunk_const(world, cx, cz);
    if (chunk == 0) return BLOCK_AIR;
    return chunk_get_block(chunk, local_coord(world_x), y, local_coord(world_z));
}

int world_set_block(World *world, s32 world_x, int y, s32 world_z, u8 block)
{
    s32 cx = floor_div_chunk(world_x);
    s32 cz = floor_div_chunk(world_z);
    Chunk *chunk = world_find_chunk(world, cx, cz);
    if (chunk == 0 || y < 0 || y >= CHUNK_SIZE_Y) return 0;
    if (!chunk_set_block(chunk, local_coord(world_x), y, local_coord(world_z), block))
        return 0;
    chunk->dirty = 1;
    rebuild_near_face_masks(world, world_x, y, world_z);
    return 1;
}

int world_find_top_block(const World *world, s32 world_x, s32 world_z)
{
    int y;
    for (y = CHUNK_SIZE_Y - 1; y >= 0; --y)
        if (world_get_block(world, world_x, y, world_z) != BLOCK_AIR) return y;
    return -1;
}
