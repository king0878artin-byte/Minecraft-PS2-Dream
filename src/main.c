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

    (void)argc;
    (void)argv;

    init_scr();
    scr_clear();
    scr_printf("Minecraft PS2 - Dream Edition\n");
    scr_printf("Milestone 3: player movement\n");

    chunk_generate(&demo_chunk, 0, 0);
    player_init(&player, &demo_chunk, 8, 8);

    padInit(0);
    if (!padPortOpen(PAD_PORT, PAD_SLOT, pad_buffer)) {
        scr_printf("ERROR: Could not open controller port 0.\n");
        for (;;) {
            DelayThread(1000000);
        }
    }

    gs = voxel_renderer_init();
    if (gs == 0) {
        scr_printf("ERROR: Graphics initialization failed.\n");
        for (;;) {
            DelayThread(1000000);
        }
    }

    for (;;) {
        struct padButtonStatus status;
        int state = padGetState(PAD_PORT, PAD_SLOT);

        if (state == PAD_STATE_STABLE || state == PAD_STATE_FINDCTP1) {
            if (padRead(PAD_PORT, PAD_SLOT, &status) > 0) {
                if (!(status.btns & PAD_LEFT)) {
                    player_move(&player, &demo_chunk, -1, 0);
                } else if (!(status.btns & PAD_RIGHT)) {
                    player_move(&player, &demo_chunk, 1, 0);
                } else if (!(status.btns & PAD_UP)) {
                    player_move(&player, &demo_chunk, 0, -1);
                } else if (!(status.btns & PAD_DOWN)) {
                    player_move(&player, &demo_chunk, 0, 1);
                }

                if (!(status.btns & PAD_START)) {
                    player_init(&player, &demo_chunk, 8, 8);
                }
            }
        }

        voxel_renderer_draw(
            gs,
            &demo_chunk,
            player.x,
            player.z,
            player.ground_y
        );

        /* Limit input repeat and leave time for the next video frame. */
        DelayThread(50000);
    }

    return 0;
}
