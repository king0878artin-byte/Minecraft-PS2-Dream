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

static unsigned char pad_buffer[PAD_BUFFER_SIZE] __attribute__((aligned(64)));
static Chunk demo_chunk;

int main(int argc, char *argv[])
{
    GSGLOBAL *gs;
    Player player;
    u16 previous_buttons = 0xffff;
    int creative = 0;

    (void)argc;
    (void)argv;

    init_scr();
    scr_clear();
    scr_printf("Minecraft PS2 - Dream Edition\n");
    scr_printf("Milestone 5: 36-slot inventory and hotbar\n");

    chunk_generate(&demo_chunk, 0, 0);
    player_init(&player, &demo_chunk, 8, 8);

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

                if (!(status.btns & PAD_LEFT)) player_move(&player, &demo_chunk, -1, 0);
                else if (!(status.btns & PAD_RIGHT)) player_move(&player, &demo_chunk, 1, 0);
                else if (!(status.btns & PAD_UP)) player_move(&player, &demo_chunk, 0, -1);
                else if (!(status.btns & PAD_DOWN)) player_move(&player, &demo_chunk, 0, 1);

                if (pressed & PAD_SELECT) creative = !creative;
                if (pressed & PAD_L2) player_select_hotbar(&player, -1);
                if (pressed & PAD_R2) player_select_hotbar(&player, 1);
                if (pressed & PAD_L1) player_break_block(&player, &demo_chunk);
                if (pressed & PAD_R1) player_place_selected(&player, &demo_chunk, creative);
                if (pressed & PAD_START) player_init(&player, &demo_chunk, 8, 8);

                previous_buttons = status.btns;
            }
        }

        voxel_renderer_draw(gs, &demo_chunk, player.x, player.z, player.ground_y);
        DelayThread(50000);
    }

    return 0;
}
