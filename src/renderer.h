#ifndef DREAM_RENDERER_H
#define DREAM_RENDERER_H

#include <gsKit.h>
#include "world.h"

/* Initialize the PS2 Graphics Synthesizer and GIF DMA channel. */
GSGLOBAL *voxel_renderer_init(void);

/* Draw one chunk and a small marker showing the player's grid position. */
void voxel_renderer_draw(
    GSGLOBAL *gs,
    const Chunk *chunk,
    int player_x,
    int player_z,
    int player_ground_y
);

#endif
