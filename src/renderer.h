#ifndef DREAM_RENDERER_H
#define DREAM_RENDERER_H

#include <gsKit.h>
#include "player.h"

GSGLOBAL *voxel_renderer_init(void);
void voxel_renderer_draw(
    GSGLOBAL *gs,
    const World *world,
    const Player *player,
    int creative,
    int inventory_open
);

#endif
