#include <tamtypes.h>
#include <kernel.h>
#include <stdio.h>
#include <debug.h>
#include <libpad.h>

#include "world.h"
#include "mesh.h"

#define PAD_PORT 0
#define PAD_SLOT 0
#define PAD_BUFFER_SIZE 256

static unsigned char pad_buffer[PAD_BUFFER_SIZE] __attribute__((aligned(64)));
static Chunk demo_chunk;

static void count_face(const VoxelFace *face, void *user_data)
{
    u32 *count = (u32 *)user_data;
    (void)face;
    ++(*count);
}

static void print_button_state(u16 buttons)
{
    scr_printf("\r\nButtons: %04x", (unsigned int)buttons);
    scr_printf("\r\nCross:%s Circle:%s Square:%s Triangle:%s",
        (buttons & PAD_CROSS) ? "-" : "ON",
        (buttons & PAD_CIRCLE) ? "-" : "ON",
        (buttons & PAD_SQUARE) ? "-" : "ON",
        (buttons & PAD_TRIANGLE) ? "-" : "ON");
    scr_printf("\r\nStart:%s Select:%s",
        (buttons & PAD_START) ? "-" : "ON",
        (buttons & PAD_SELECT) ? "-" : "ON");
}

int main(int argc, char *argv[])
{
    u32 visible_faces = 0;

    (void)argc;
    (void)argv;

    init_scr();
    scr_clear();
    scr_printf("Minecraft PS2 - Dream Edition\n");
    scr_printf("Milestone 1: voxel terrain core\n\n");

    chunk_generate(&demo_chunk, 0, 0);
    visible_faces = chunk_build_visible_faces(&demo_chunk, count_face, &visible_faces);

    scr_printf("Generated chunk: 16 x 32 x 16\n");
    scr_printf("Visible voxel faces: %lu\n", (unsigned long)visible_faces);
    scr_printf("Terrain data: %lu bytes\n", (unsigned long)sizeof(demo_chunk.blocks));
    scr_printf("\nStarting DualShock 2 input...\n");

    padInit(0);
    if (!padPortOpen(PAD_PORT, PAD_SLOT, pad_buffer)) {
        scr_printf("ERROR: Could not open controller port 0.\n");
        for (;;) {
            DelayThread(1000000);
        }
    }

    scr_printf("Controller port 0 opened. Press buttons...\n");

    for (;;) {
        struct padButtonStatus status;
        int state = padGetState(PAD_PORT, PAD_SLOT);

        if (state == PAD_STATE_STABLE || state == PAD_STATE_FINDCTP1) {
            if (padRead(PAD_PORT, PAD_SLOT, &status) > 0) {
                print_button_state(status.btns);
            }
        } else {
            scr_printf("\r\nController state: %d", state);
        }

        DelayThread(16666);
    }

    return 0;
}
