#include <tamtypes.h>
#include <kernel.h>
#include <stdio.h>
#include <debug.h>
#include <libpad.h>

#include "world.h"
#include "renderer.h"

#define PAD_PORT 0
#define PAD_SLOT 0
#define PAD_BUFFER_SIZE 256

static unsigned char pad_buffer[PAD_BUFFER_SIZE] __attribute__((aligned(64)));
static Chunk demo_chunk;

int main(int argc, char *argv[])
{
    GSGLOBAL *gs;
    int pan_x = 0;
    int pan_y = 0;

    (void)argc;
    (void)argv;

    init_scr();
    scr_clear();
    scr_printf("Minecraft PS2 - Dream Edition\n");
    scr_printf("Starting voxel scene...\n");

    chunk_generate(&demo_chunk, 0, 0);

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
                if (!(status.btns & PAD_LEFT))  pan_x -= 2;
                if (!(status.btns & PAD_RIGHT)) pan_x += 2;
                if (!(status.btns & PAD_UP))    pan_y -= 2;
                if (!(status.btns & PAD_DOWN))  pan_y += 2;
                if (!(status.btns & PAD_START)) {
                    pan_x = 0;
                    pan_y = 0;
                }
            }
        }

        voxel_renderer_draw(gs, &demo_chunk, pan_x, pan_y);
    }

    return 0;
}
