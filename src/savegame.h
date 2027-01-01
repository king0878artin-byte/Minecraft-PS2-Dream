#ifndef DREAM_SAVEGAME_H
#define DREAM_SAVEGAME_H

#include "world.h"
#include "player.h"

int savegame_save(const World *world, const Player players[2],
                  const int creative[2], int player_count);
int savegame_load(World *world, Player players[2],
                  int creative[2], int *player_count);

#endif
