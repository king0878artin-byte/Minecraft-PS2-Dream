#include <tamtypes.h>
#include <kernel.h>
#include <stdio.h>
#include <debug.h>
#include <libpad.h>
#include <string.h>

#include "world.h"
#include "player.h"
#include "renderer.h"
#include "profiles.h"

#define PAD_COUNT 2
#define PAD_BUFFER_SIZE 256
#define FRAME_DELTA_SECONDS 0.016f
#define STICK_DEADZONE 16
#define CAMERA_TURN_RATE 2.2f
#define CAMERA_PITCH_RATE 1.7f
#define PROFILE_NAME_MAX PROFILE_NAME_LENGTH
#define NAME_CHAR_COUNT 36

static unsigned char pad_buffers[PAD_COUNT][PAD_BUFFER_SIZE]
    __attribute__((aligned(64)));
static World game_world;
static const char name_characters[NAME_CHAR_COUNT + 1] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

static s32 floor_chunk(s32 value)
{
    if (value >= 0) return value / CHUNK_SIZE_X;
    return -(((-value) + CHUNK_SIZE_X - 1) / CHUNK_SIZE_X);
}

static float stick_axis(unsigned char value, int invert)
{
    int centered = (int)value - 128;
    if (invert) centered = -centered;
    if (centered > -STICK_DEADZONE && centered < STICK_DEADZONE) return 0.0f;
    if (centered > 0) centered -= STICK_DEADZONE;
    else centered += STICK_DEADZONE;
    return (float)centered / (float)(127 - STICK_DEADZONE);
}

static int configure_controller_analog(int port)
{
    int attempt;
    int state;
    for (attempt = 0; attempt < 100; ++attempt) {
        state = padGetState(port, 0);
        if (state == PAD_STATE_STABLE || state == PAD_STATE_FINDCTP1) break;
        DelayThread(10000);
    }
    if (attempt == 100) return 0;
    padSetMainMode(port, 0, PAD_MMODE_DUALSHOCK, PAD_MMODE_LOCK);
    for (attempt = 0; attempt < 100; ++attempt) {
        state = padGetState(port, 0);
        if (state == PAD_STATE_STABLE || state == PAD_STATE_FINDCTP1) return 1;
        DelayThread(10000);
    }
    return 0;
}

static void process_name_editor(
    int port, u16 pressed, PlayerProfiles *profiles,
    int *editing, char draft[PROFILE_NAME_LENGTH + 1], int *selected)
{
    int length = (int)strlen(draft);
    if (pressed & PAD_LEFT) *selected = (*selected % 6 == 0)
        ? (*selected + 5) % NAME_CHAR_COUNT : *selected - 1;
    if (pressed & PAD_RIGHT) *selected = (*selected % 6 == 5)
        ? (*selected + 1) % NAME_CHAR_COUNT : *selected + 1;
    if (pressed & PAD_UP) *selected = (*selected - 6 + NAME_CHAR_COUNT) % NAME_CHAR_COUNT;
    if (pressed & PAD_DOWN) *selected = (*selected + 6) % NAME_CHAR_COUNT;

    if ((pressed & PAD_CROSS) && length < PROFILE_NAME_MAX) {
        draft[length] = name_characters[*selected];
        draft[length + 1] = '\0';
    }
    if (pressed & PAD_SQUARE) {
        length = (int)strlen(draft);
        if (length > 0) draft[length - 1] = '\0';
    }
    if ((pressed & PAD_START) && draft[0] != '\0') {
        strncpy(profiles->names[port], draft, PROFILE_NAME_LENGTH);
        profiles->names[port][PROFILE_NAME_LENGTH] = '\0';
        profiles_save(profiles);
        *editing = 0;
    }
}

static void process_controller(
    int port, Player *player, u16 *previous_buttons,
    int *creative, int *inventory_open, World *world,
    PlayerProfiles *profiles, int *joined,
    int *name_editing, char draft_names[2][PROFILE_NAME_LENGTH + 1],
    int selected_chars[2])
{
    struct padButtonStatus status;
    int state = padGetState(port, 0);
    if (state != PAD_STATE_STABLE && state != PAD_STATE_FINDCTP1) return;
    if (padRead(port, 0, &status) == 0) return;

    {
        u16 pressed = (u16)(*previous_buttons & (u16)~status.btns);

        if (name_editing[port]) {
            process_name_editor(port, pressed, profiles, &name_editing[port],
                                draft_names[port], &selected_chars[port]);
            *previous_buttons = status.btns;
            return;
        }

        /* Player one's Start invites the connected second controller. */
        if (port == 0 && (pressed & PAD_START) && !joined[1]) {
            int second_state = padGetState(1, 0);
            if (second_state == PAD_STATE_STABLE ||
                second_state == PAD_STATE_FINDCTP1) {
                joined[1] = 1;
                if (profiles->names[1][0] == '\0') {
                    name_editing[1] = 1;
                    draft_names[1][0] = '\0';
                    selected_chars[1] = 0;
                } else {
                    strncpy(draft_names[1], profiles->names[1],
                            PROFILE_NAME_LENGTH);
                    draft_names[1][PROFILE_NAME_LENGTH] = '\0';
                }
            }
        }

        if (pressed & PAD_TRIANGLE) *inventory_open = !*inventory_open;

        if (*inventory_open) {
            int mx = stick_axis(status.rjoy_h, 0) > 0.45f ? 1 :
                     stick_axis(status.rjoy_h, 0) < -0.45f ? -1 : 0;
            int my = stick_axis(status.rjoy_v, 1) > 0.45f ? 1 :
                     stick_axis(status.rjoy_v, 1) < -0.45f ? -1 : 0;
            if (pressed & PAD_LEFT) player_move_inventory_cursor(player, -1, 0);
            if (pressed & PAD_RIGHT) player_move_inventory_cursor(player, 1, 0);
            if (pressed & PAD_UP) player_move_inventory_cursor(player, 0, -1);
            if (pressed & PAD_DOWN) player_move_inventory_cursor(player, 0, 1);
            if (mx || my) player_move_inventory_cursor(player, mx, my);
            if (pressed & PAD_R3)
                player_swap_inventory_slots(player, player->inventory_cursor,
                                            player->selected_hotbar);
            if (pressed & PAD_CROSS)
                player_swap_inventory_slots(player, player->inventory_cursor,
                                            player->selected_hotbar);
        } else {
            float forward = stick_axis(status.ljoy_v, 1);
            float strafe = stick_axis(status.ljoy_h, 0);
            float look_yaw = stick_axis(status.rjoy_h, 0) *
                             CAMERA_TURN_RATE * FRAME_DELTA_SECONDS;
            float look_pitch = stick_axis(status.rjoy_v, 1) *
                               CAMERA_PITCH_RATE * FRAME_DELTA_SECONDS;
            player_look(player, -look_yaw, look_pitch);
            player_move_camera(player, world, forward, strafe,
                               FRAME_DELTA_SECONDS);
            if (pressed & PAD_CIRCLE) player_jump(player);
            if (pressed & PAD_L1) player_break_target(player, world);
            if (pressed & PAD_R1) player_place_target(player, world, *creative);
        }

        if (pressed & PAD_SELECT) *creative = !*creative;
        if (pressed & PAD_L2) player_select_hotbar(player, -1);
        if (pressed & PAD_R2) player_select_hotbar(player, 1);
        *previous_buttons = status.btns;
    }
}

int main(int argc, char *argv[])
{
    GSGLOBAL *gs;
    Player players[PAD_COUNT];
    PlayerProfiles profiles;
    u16 previous_buttons[PAD_COUNT] = {0xffff, 0xffff};
    int creative[PAD_COUNT] = {0, 0};
    int inventory_open[PAD_COUNT] = {0, 0};
    int pad_open[PAD_COUNT] = {0, 0};
    int joined[PAD_COUNT] = {1, 0};
    int name_editing[PAD_COUNT] = {0, 0};
    int selected_chars[PAD_COUNT] = {0, 0};
    char draft_names[PAD_COUNT][PROFILE_NAME_LENGTH + 1];
    int player_count = 1;

    (void)argc;
    (void)argv;
    init_scr();
    scr_clear();
    scr_printf("Minecraft PS2 - Dream Edition\n");
    scr_printf("Loading player profiles from memory card mc0...\n");

    memset(&profiles, 0, sizeof(profiles));
    memset(draft_names, 0, sizeof(draft_names));
    if (!profiles_init()) scr_printf("Memory card service unavailable. Names won't persist.\n");
    else if (!profiles_load(&profiles)) scr_printf("No saved profiles yet.\n");

    strncpy(draft_names[0], profiles.names[0], PROFILE_NAME_LENGTH);
    strncpy(draft_names[1], profiles.names[1], PROFILE_NAME_LENGTH);
    name_editing[0] = profiles.names[0][0] == '\0';

    world_init(&game_world, 0, 0);
    player_init(&players[0], &game_world, 8, 8);
    player_init(&players[1], &game_world, 12, 8);

    padInit(0);
    pad_open[0] = padPortOpen(0, 0, pad_buffers[0]);
    if (!pad_open[0] || !configure_controller_analog(0)) {
        scr_printf("ERROR: Controller 1 is not ready in analog mode.\n");
        for (;;) DelayThread(1000000);
    }

    pad_open[1] = padPortOpen(1, 0, pad_buffers[1]);
    if (pad_open[1] && !configure_controller_analog(1))
        pad_open[1] = 0;
    if (!pad_open[1]) scr_printf("Connect controller 2, then press Start to join.\n");

    gs = voxel_renderer_init();
    if (gs == 0) {
        scr_printf("ERROR: Graphics initialization failed.\n");
        for (;;) DelayThread(1000000);
    }

    for (;;) {
        int port;
        int second_state = pad_open[1] ? padGetState(1, 0) : PAD_STATE_DISCONN;
        player_count = (joined[1] &&
            (second_state == PAD_STATE_STABLE ||
             second_state == PAD_STATE_FINDCTP1)) ? 2 : 1;

        for (port = 0; port < player_count; ++port) {
            if (!pad_open[port]) continue;
            process_controller(
                port, &players[port], &previous_buttons[port],
                &creative[port], &inventory_open[port], &game_world,
                &profiles, joined, name_editing, draft_names, selected_chars);
            if (!name_editing[port])
                player_update_physics(&players[port], FRAME_DELTA_SECONDS);
        }

        {
            s32 center_x = players[0].x;
            s32 center_z = players[0].z;
            if (player_count == 2) {
                center_x = (players[0].x + players[1].x) / 2;
                center_z = (players[0].z + players[1].z) / 2;
            }
            world_update_center(&game_world,
                floor_chunk(center_x), floor_chunk(center_z));
        }

        voxel_renderer_draw(gs, &game_world, players,
                            creative, inventory_open, draft_names,
                            name_editing, selected_chars, player_count);
        DelayThread(16000);
    }
    return 0;
}
