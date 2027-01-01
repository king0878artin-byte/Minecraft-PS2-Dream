#ifndef DREAM_PLAYER_H
#define DREAM_PLAYER_H

#include "world.h"

typedef struct {
    int x;
    int z;
    int ground_y;
} Player;

void player_init(Player *player, const Chunk *chunk, int x, int z);
void player_move(Player *player, const Chunk *chunk, int dx, int dz);

#endif
