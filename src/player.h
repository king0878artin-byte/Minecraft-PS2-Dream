#ifndef DREAM_PLAYER_H
#define DREAM_PLAYER_H

#include "world.h"

typedef struct {
    int x;
    int z;
    int ground_y;
    int blocks;
} Player;

void player_init(Player *player, const Chunk *chunk, int x, int z);
void player_move(Player *player, const Chunk *chunk, int dx, int dz);
int player_break_block(Player *player, Chunk *chunk);
int player_place_block(Player *player, Chunk *chunk, u8 block, int creative);

#endif
