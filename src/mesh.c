#include "mesh.h"

static const s8 neighbor_offset[6][3] = {
    { 0,  1,  0},
    { 0, -1,  0},
    { 1,  0,  0},
    {-1,  0,  0},
    { 0,  0,  1},
    { 0,  0, -1}
};

u32 chunk_build_visible_faces(
    const Chunk *chunk,
    VoxelFaceCallback callback,
    void *user_data)
{
    u32 face_count = 0;
    int x, y, z, direction;

    for (y = 0; y < CHUNK_SIZE_Y; ++y) {
        for (z = 0; z < CHUNK_SIZE_Z; ++z) {
            for (x = 0; x < CHUNK_SIZE_X; ++x) {
                u8 block = chunk_get_block(chunk, x, y, z);

                if (block == BLOCK_AIR) {
                    continue;
                }

                for (direction = 0; direction < 6; ++direction) {
                    int nx = x + neighbor_offset[direction][0];
                    int ny = y + neighbor_offset[direction][1];
                    int nz = z + neighbor_offset[direction][2];

                    if (chunk_get_block(chunk, nx, ny, nz) == BLOCK_AIR) {
                        VoxelFace face;
                        face.x = (u8)x;
                        face.y = (u8)y;
                        face.z = (u8)z;
                        face.direction = (u8)direction;
                        face.block = block;

                        if (callback != 0) {
                            callback(&face, user_data);
                        }
                        ++face_count;
                    }
                }
            }
        }
    }

    return face_count;
}
