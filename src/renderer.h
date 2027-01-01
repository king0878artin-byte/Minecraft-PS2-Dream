#ifndef DREAM_RENDERER_H
#define DREAM_RENDERER_H

#include <gsKit.h>
#include "player.h"

/* Initialize the PS2 Graphics Synthesizer and GIF DMA channel. */
GSGLOBAL *voxel_renderer_init(void);

/* Draw the voxel scene, nine-slot hotbar, and optional 36-slot inventory. */
void voxel_renderer_draw(
    GSGLOBAL *gs,
    const Chunk *chunk,
    const Player *player,
    int creative,
    int inventory_open
);

#endif
