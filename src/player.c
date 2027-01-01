#include "player.h"

static int find_ground(const Chunk *chunk, int x, int z)
{
    int y;

    for (y = CHUNK_SIZE_Y - 1; y >= 0; --y) {
        if (chunk_get_block(chunk, x, y, z) != BLOCK_AIR) {
            return y;
        }
    }

    return 0;
}

void player_init(Player *player, const Chunk *chunk, int x, int z)
{
    if (x < 1) x = 1;
    if (x > CHUNK_SIZE_X - 2) x = CHUNK_SIZE_X - 2;
    if (z < 1) z = 1;
    if (z > CHUNK_SIZE_Z - 2) z = CHUNK_SIZE_Z - 2;

    player->x = x;
    player->z = z;
    player->ground_y = find_ground(chunk, x, z);
}

void player_move(Player *player, const Chunk *chunk, int dx, int dz)
{
    int next_x = player->x + dx;
    int next_z = player->z + dz;

    /* Keep the player inside this prototype chunk until streaming exists. */
    if (next_x < 1 || next_x >= CHUNK_SIZE_X - 1 ||
        next_z < 1 || next_z >= CHUNK_SIZE_Z - 1) {
        return;
    }

    player->x = next_x;
    player->z = next_z;
    player->ground_y = find_ground(chunk, next_x, next_z);
}
