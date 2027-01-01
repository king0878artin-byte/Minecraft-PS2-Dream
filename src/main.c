#include <tamtypes.h>
#include <kernel.h>
#include <stdio.h>
#include <debug.h>
#include <libpad.h>

#include "world.h"
#include "player.h"
#include "renderer.h"

#define PAD_PORT 0
#define PAD_SLOT 0
#define PAD_BUFFER_SIZE 256
#define FRAME_DELTA_SECONDS 0.016f

static unsigned char pad_buffer[PAD_BUFFER_SIZE] __attribute__((aligned(64)));
static World game_world;

static s32 floor_chunk(s32 value)
{
    if (value >= 0) return value / CHUNK_SIZE_X;
    return -(((-value) + CHUNK_SIZE_X - 1) / CHUNK_SIZE_X);
}

int main(int argc, char *argv[])
{
    GSGLOBAL *gs;
    Player player;
    u16 previous_buttons = 0xffff;
    int creative = 0;
    int inventory_open = 0;

    (void)argc;
    (void)argv;
    init_scr();
    scr_clear();
    scr_printf("Minecraft PS2 - Dream Edition\n");
    scr_printf("uLaunchELF compatible standard PS2 ELF target\n");

    world_init(&game_world, 0, 0);
    player_init(&player, &game_world, 8, 8);

    padInit(0);
    if (!padPortOpen(PAD_PORT, PAD_SLOT, pad_buffer)) {
        scr_printf("ERROR: Could not open controller port 0.\n");
        for (;;) DelayThread(1000000);
    }

    gs = voxel_renderer_init();
    if (gs == 0) {
        scr_printf("ERROR: Graphics initialization failed.\n");
        for (;;) DelayThread(1000000);
    }

    for (;;) {
        struct padButtonStatus status;
        int state = padGetState(PAD_PORT, PAD_SLOT);

        if (state == PAD_STATE_STABLE || state == PAD_STATE_FINDCTP1) {
            if (padRead(PAD_PORT, PAD_SLOT, &status) > 0) {
                u16 pressed = (u16)(previous_buttons & (u16)~status.btns);

                if (pressed & PAD_TRIANGLE) inventory_open = !inventory_open;

                if (inventory_open) {
                    if (pressed & PAD_LEFT) player_move_inventory_cursor(&player, -1, 0);
                    if (pressed & PAD_RIGHT) player_move_inventory_cursor(&player, 1, 0);
                    if (pressed & PAD_UP) player_move_inventory_cursor(&player, 0, -1);
                    if (pressed & PAD_DOWN) player_move_inventory_cursor(&player, 0, 1);
                    if (pressed & PAD_CROSS)
                        player_swap_inventory_slots(&player, player.inventory_cursor,
                                                    player.selected_hotbar);
                } else {
                    if (pressed & PAD_LEFT) player_move(&player, &game_world, -1, 0);
                    else if (pressed & PAD_RIGHT) player_move(&player, &game_world, 1, 0);
                    else if (pressed & PAD_UP) player_move(&player, &game_world, 0, -1);
                    else if (pressed & PAD_DOWN) player_move(&player, &game_world, 0, 1);
                    if (pressed & PAD_CIRCLE) player_jump(&player);
                    if (pressed & PAD_L1) player_break_block(&player, &game_world);
                    if (pressed & PAD_R1) player_place_selected(&player, &game_world, creative);
                }

                if (pressed & PAD_SELECT) creative = !creative;
                if (pressed & PAD_L2) player_select_hotbar(&player, -1);
                if (pressed & PAD_R2) player_select_hotbar(&player, 1);
                if (pressed & PAD_START) player_reset_position(&player, &game_world, 8, 8);

                previous_buttons = status.btns;
            }
        }

        player_update_physics(&player, FRAME_DELTA_SECONDS);
        world_update_center(&game_world,
            floor_chunk(player.x), floor_chunk(player.z));

        voxel_renderer_draw(gs, &game_world, &player, creative, inventory_open);
        DelayThread(16000);
    }
    return 0;
}
