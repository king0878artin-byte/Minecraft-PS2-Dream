#include "player.h"

static int find_ground(const Chunk *chunk, int x, int z)
{
    return chunk_find_top_block(chunk, x, z);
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
    player->blocks = 32;
}

void player_move(Player *player, const Chunk *chunk, int dx, int dz)
{
    int next_x = player->x + dx;
    int next_z = player->z + dz;
    int next_ground;

    if (next_x < 1 || next_x >= CHUNK_SIZE_X - 1 ||
        next_z < 1 || next_z >= CHUNK_SIZE_Z - 1) return;

    next_ground = find_ground(chunk, next_x, next_z);
    if (next_ground < 0) return;

    player->x = next_x;
    player->z = next_z;
    player->ground_y = next_ground;
}

int player_break_block(Player *player, Chunk *chunk)
{
    int y = chunk_find_top_block(chunk, player->x, player->z);
    u8 block;

    if (y <= 0) return 0;
    block = chunk_get_block(chunk, player->x, y, player->z);
    if (block == BLOCK_AIR) return 0;

    if (!chunk_set_block(chunk, player->x, y, player->z, BLOCK_AIR)) return 0;
    if (player->blocks < 64) ++player->blocks;

    player->ground_y = chunk_find_top_block(chunk, player->x, player->z);
    return 1;
}

int player_place_block(Player *player, Chunk *chunk, u8 block, int creative)
{
    int y = chunk_find_top_block(chunk, player->x, player->z) + 1;

    if (y < 1 || y >= CHUNK_SIZE_Y) return 0;
    if (!creative && player->blocks <= 0) return 0;
    if (!chunk_set_block(chunk, player->x, y, player->z, block)) return 0;

    if (!creative) --player->blocks;
    player->ground_y = y;
    return 1;
}
