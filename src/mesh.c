#include "mesh.h"

static const s8 neighbor_offset[6][3] = {
    { 0,  1,  0},
    { 0, -1,  0},
    { 1,  0,  0},
    {-1,  0,  0},
    { 0,  0,  1},
    { 0,  0, -1}
};

static const s8 face_normal[6][3] = {
    { 0,  1,  0},
    { 0, -1,  0},
    { 1,  0,  0},
    {-1,  0,  0},
    { 0,  0,  1},
    { 0,  0, -1}
};

static float abs_float(float value)
{
    return value < 0.0f ? -value : value;
}

static s32 floor_float(float value)
{
    s32 result = (s32)value;
    if ((float)result > value) --result;
    return result;
}

static s32 floor_div_chunk(s32 value)
{
    if (value >= 0) return value / CHUNK_SIZE_X;
    return -(((-value) + CHUNK_SIZE_X - 1) / CHUNK_SIZE_X);
}

static int local_coord(s32 value)
{
    s32 result = value % CHUNK_SIZE_X;
    if (result < 0) result += CHUNK_SIZE_X;
    return (int)result;
}

/* Cache the current chunk while a ray crosses the world. Chunk lookup is
   therefore performed only when the ray enters a different chunk. */
static u8 ray_get_block(
    const World *world,
    s32 wx, int y, s32 wz,
    const Chunk **cached_chunk,
    s32 *cached_cx,
    s32 *cached_cz)
{
    s32 cx, cz;
    if (y < 0 || y >= CHUNK_SIZE_Y) return BLOCK_AIR;

    cx = floor_div_chunk(wx);
    cz = floor_div_chunk(wz);
    if (*cached_chunk == 0 || cx != *cached_cx || cz != *cached_cz) {
        *cached_chunk = world_find_chunk_const(world, cx, cz);
        *cached_cx = cx;
        *cached_cz = cz;
    }
    if (*cached_chunk == 0) return BLOCK_AIR;

    return chunk_get_block(
        *cached_chunk, local_coord(wx), y, local_coord(wz));
}

int world_ray_is_occluded(
    const World *world,
    float start_x, float start_y, float start_z,
    float end_x, float end_y, float end_z)
{
    float dx = end_x - start_x;
    float dy = end_y - start_y;
    float dz = end_z - start_z;
    float largest = abs_float(dx);
    int steps, i;
    s32 last_x = 0x7fffffff, last_y = 0x7fffffff, last_z = 0x7fffffff;
    s32 cached_cx = 0x7fffffff, cached_cz = 0x7fffffff;
    const Chunk *cached_chunk = 0;

    if (abs_float(dy) > largest) largest = abs_float(dy);
    if (abs_float(dz) > largest) largest = abs_float(dz);
    steps = (int)(largest * 2.0f) + 1;
    if (steps < 2) return 0;
    if (steps > 96) steps = 96;

    for (i = 1; i < steps; ++i) {
        float t = (float)i / (float)steps;
        s32 x = floor_float(start_x + dx * t);
        s32 y = floor_float(start_y + dy * t);
        s32 z = floor_float(start_z + dz * t);
        u8 block;

        if (x == last_x && y == last_y && z == last_z) continue;
        last_x = x;
        last_y = y;
        last_z = z;

        block = ray_get_block(world, x, (int)y, z,
                              &cached_chunk, &cached_cx, &cached_cz);
        if (block != BLOCK_AIR && block != BLOCK_LEAVES) return 1;
    }
    return 0;
}

static u8 neighbor_block(
    const World *world,
    const Chunk *chunk,
    const Chunk *positive_x,
    const Chunk *negative_x,
    const Chunk *positive_z,
    const Chunk *negative_z,
    int x, int y, int z)
{
    if (y < 0 || y >= CHUNK_SIZE_Y) return BLOCK_AIR;
    if (x >= 0 && x < CHUNK_SIZE_X && z >= 0 && z < CHUNK_SIZE_Z)
        return chunk_get_block(chunk, x, y, z);

    if (x >= CHUNK_SIZE_X && positive_x != 0)
        return chunk_get_block(positive_x, 0, y, z);
    if (x < 0 && negative_x != 0)
        return chunk_get_block(negative_x, CHUNK_SIZE_X - 1, y, z);
    if (z >= CHUNK_SIZE_Z && positive_z != 0)
        return chunk_get_block(positive_z, x, y, 0);
    if (z < 0 && negative_z != 0)
        return chunk_get_block(negative_z, x, y, CHUNK_SIZE_Z - 1);

    /* The legacy local-chunk path treats missing neighbors as air. */
    (void)world;
    return BLOCK_AIR;
}

static int block_in_view(
    const VoxelView *view,
    float x, float y, float z)
{
    float dx = x - view->x;
    float dy = y - view->y;
    float dz = z - view->z;
    float distance2 = dx * dx + dy * dy + dz * dz;
    float max_distance = view->max_distance;
    float dot = dx * view->forward_x +
                dy * view->forward_y +
                dz * view->forward_z;
    float forward2 = view->forward_x * view->forward_x +
                     view->forward_y * view->forward_y +
                     view->forward_z * view->forward_z;
    float cos_half_fov = view->cos_half_fov;

    if (max_distance > 0.0f && distance2 > max_distance * max_distance)
        return 0;
    if (dot <= 0.0f || forward2 <= 0.0f) return 0;
    if (cos_half_fov > 0.0f &&
        dot * dot < cos_half_fov * cos_half_fov * distance2 * forward2)
        return 0;
    return 1;
}

static int face_points_toward_camera(
    const VoxelView *view,
    float x, float y, float z,
    int direction)
{
    float dx = view->x - x;
    float dy = view->y - y;
    float dz = view->z - z;
    return face_normal[direction][0] * dx +
           face_normal[direction][1] * dy +
           face_normal[direction][2] * dz > 0.0f;
}

static u32 build_faces(
    const World *world,
    const Chunk *chunk,
    const VoxelView *view,
    VoxelFaceCallback callback,
    void *user_data)
{
    u32 face_count = 0;
    int x, y, z, direction;
    const Chunk *positive_x = 0;
    const Chunk *negative_x = 0;
    const Chunk *positive_z = 0;
    const Chunk *negative_z = 0;

    if (world != 0) {
        positive_x = world_find_chunk_const(world, chunk->chunk_x + 1, chunk->chunk_z);
        negative_x = world_find_chunk_const(world, chunk->chunk_x - 1, chunk->chunk_z);
        positive_z = world_find_chunk_const(world, chunk->chunk_x, chunk->chunk_z + 1);
        negative_z = world_find_chunk_const(world, chunk->chunk_x, chunk->chunk_z - 1);
    }

    /* Reject an entire chunk before scanning its 8,192 block cells. */
    if (view != 0 && view->max_distance > 0.0f) {
        float cx = (float)(chunk->chunk_x * CHUNK_SIZE_X) + 8.0f;
        float cy = 16.0f;
        float cz = (float)(chunk->chunk_z * CHUNK_SIZE_Z) + 8.0f;
        float dx = cx - view->x;
        float dy = cy - view->y;
        float dz = cz - view->z;
        float reach = view->max_distance + 14.0f;
        if (dx * dx + dy * dy + dz * dz > reach * reach) return 0;
    }

    for (y = 0; y < CHUNK_SIZE_Y; ++y) {
        for (z = 0; z < CHUNK_SIZE_Z; ++z) {
            for (x = 0; x < CHUNK_SIZE_X; ++x) {
                u8 block = chunk_get_block(chunk, x, y, z);
                float wx, wy, wz;

                if (block == BLOCK_AIR) continue;
                wx = (float)(chunk->chunk_x * CHUNK_SIZE_X + x) + 0.5f;
                wy = (float)y + 0.5f;
                wz = (float)(chunk->chunk_z * CHUNK_SIZE_Z + z) + 0.5f;

                if (view != 0 && !block_in_view(view, wx, wy, wz)) continue;

                for (direction = 0; direction < 6; ++direction) {
                    int nx = x + neighbor_offset[direction][0];
                    int ny = y + neighbor_offset[direction][1];
                    int nz = z + neighbor_offset[direction][2];
                    u8 neighbor;

                    if (world != 0) {
                        neighbor = neighbor_block(world, chunk,
                            positive_x, negative_x, positive_z, negative_z,
                            nx, ny, nz);
                    } else {
                        neighbor = chunk_get_block(chunk, nx, ny, nz);
                    }

                    if (neighbor != BLOCK_AIR) continue;

                    if (view != 0) {
                        float fx = wx + (float)face_normal[direction][0] * 0.51f;
                        float fy = wy + (float)face_normal[direction][1] * 0.51f;
                        float fz = wz + (float)face_normal[direction][2] * 0.51f;

                        if (!face_points_toward_camera(view, fx, fy, fz, direction))
                            continue;
                        if (view->occlusion_culling &&
                            world_ray_is_occluded(world,
                                view->x, view->y, view->z, fx, fy, fz))
                            continue;
                    }

                    if (callback != 0) {
                        VoxelFace face;
                        face.x = (u8)x;
                        face.y = (u8)y;
                        face.z = (u8)z;
                        face.direction = (u8)direction;
                        face.block = block;
                        callback(&face, user_data);
                    }
                    ++face_count;
                }
            }
        }
    }
    return face_count;
}

u32 chunk_build_visible_faces(
    const Chunk *chunk,
    VoxelFaceCallback callback,
    void *user_data)
{
    return build_faces(0, chunk, 0, callback, user_data);
}

u32 world_build_visible_faces(
    const World *world,
    const Chunk *chunk,
    VoxelFaceCallback callback,
    void *user_data)
{
    return build_faces(world, chunk, 0, callback, user_data);
}

u32 world_build_visible_faces_view(
    const World *world,
    const Chunk *chunk,
    const VoxelView *view,
    VoxelFaceCallback callback,
    void *user_data)
{
    return build_faces(world, chunk, view, callback, user_data);
}
