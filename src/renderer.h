#ifndef DREAM_RENDERER_H
#define DREAM_RENDERER_H

#include <gsKit.h>
#include "world.h"

/* Initialize the PS2 Graphics Synthesizer and GIF DMA channel. */
GSGLOBAL *voxel_renderer_init(void);

/* Draw one chunk using a compact isometric projection. */
void voxel_renderer_draw(
    GSGLOBAL *gs,
    const Chunk *chunk,
    int pan_x,
    int pan_y
);

#endif
