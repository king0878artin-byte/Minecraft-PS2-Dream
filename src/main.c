#include <tamtypes.h>
#include <kernel.h>
#include <stdio.h>
#include <debug.h>
#include <libpad.h>

#define PAD_PORT 0
#define PAD_SLOT 0
#define PAD_BUFFER_SIZE 256

static unsigned char pad_buffer[PAD_BUFFER_SIZE] __attribute__((aligned(64)));

static void print_button_state(u16 buttons)
{
    /* libpad reports pressed buttons as cleared bits (active-low). */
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
    (void)argc;
    (void)argv;

    init_scr();
    scr_clear();
    scr_printf("Minecraft PS2 - Dream Edition\n");
    scr_printf("Milestone 0: controller test\n\n");

    padInit(0);
    if (!padPortOpen(PAD_PORT, PAD_SLOT, pad_buffer)) {
        scr_printf("ERROR: Could not open controller port 0.\n");
        scr_printf("Connect a DualShock 2 and restart the ELF.\n");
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
