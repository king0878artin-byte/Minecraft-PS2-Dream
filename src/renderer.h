#ifndef DREAM_RENDERER_H
#define DREAM_RENDERER_H

#include <gsKit.h>
#include "player.h"
#include "profiles.h"

GSGLOBAL *voxel_renderer_init(void);
void voxel_renderer_draw(
    GSGLOBAL *gs,
    const World *world,
    const Player players[2],
    const int creative[2],
    const int cheats_enabled[2],
    const int inventory_open[2],
    const int menu_open[2],
    const int settings_open[2],
    const float menu_cursor_x[2],
    const float menu_cursor_y[2],
    const float camera_sensitivity[2],
    const char draft_names[2][PROFILE_NAME_LENGTH + 1],
    const int name_editing[2],
    const int selected_chars[2],
    int player_count
);

#endif
