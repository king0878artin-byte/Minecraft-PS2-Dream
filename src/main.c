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
#include "map_storage.h"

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
    int *creative,
    int *inventory_open, int *menu_open,
    int *settings_open, float *menu_cursor_x, float *menu_cursor_y,
    float *camera_sensitivity, int *cheats_enabled,
    float viewport_width, float viewport_height,
    World *world,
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

        /* L3 opens this player's independent in-game menu. */
        if (pressed & PAD_L3) {
            *menu_open = !*menu_open;
            *settings_open = 0;
            if (*menu_open) {
                *menu_cursor_x = viewport_width * 0.5f;
                *menu_cursor_y = viewport_height * 0.5f;
            }
        }

        if (*menu_open) {
            float mx = stick_axis(status.rjoy_h, 0);
            float my = stick_axis(status.rjoy_v, 1);
            *menu_cursor_x += mx * 250.0f * FRAME_DELTA_SECONDS;
            *menu_cursor_y += my * 250.0f * FRAME_DELTA_SECONDS;
            if (*menu_cursor_x < 0.0f) *menu_cursor_x = 0.0f;
            if (*menu_cursor_y < 0.0f) *menu_cursor_y = 0.0f;
            if (*menu_cursor_x > viewport_width - 1.0f)
                *menu_cursor_x = viewport_width - 1.0f;
            if (*menu_cursor_y > viewport_height - 1.0f)
                *menu_cursor_y = viewport_height - 1.0f;

            if (pressed & PAD_R3) {
                float panel_x = (viewport_width - 160.0f) * 0.5f;
                float panel_height = *settings_open ? 175.0f : 170.0f;
                float panel_y = (viewport_height - panel_height) * 0.5f;
                float button_x = panel_x + 18.0f;
                float button_w = 124.0f;
                if (!*settings_open) {
                    if (*menu_cursor_x >= button_x &&
                        *menu_cursor_x <= button_x + button_w &&
                        *menu_cursor_y >= panel_y + 36.0f &&
                        *menu_cursor_y <= panel_y + 58.0f) {
                        *menu_open = 0;
                    } else if (*menu_cursor_x >= button_x &&
                        *menu_cursor_x <= button_x + button_w &&
                        *menu_cursor_y >= panel_y + 66.0f &&
                        *menu_cursor_y <= panel_y + 88.0f) {
                        *settings_open = 1;
                    } else if (*menu_cursor_x >= button_x &&
                        *menu_cursor_x <= button_x + button_w &&
                        *menu_cursor_y >= panel_y + 96.0f &&
                        *menu_cursor_y <= panel_y + 118.0f) {
                        map_storage_flush(world);
                    }
                } else {
                    if (*menu_cursor_x >= button_x &&
                        *menu_cursor_x <= button_x + button_w &&
                        *menu_cursor_y >= panel_y + 36.0f &&
                        *menu_cursor_y <= panel_y + 58.0f) {
                        *camera_sensitivity -= 0.15f;
                        if (*camera_sensitivity < 0.35f) *camera_sensitivity = 0.35f;
                    } else if (*menu_cursor_x >= button_x &&
                        *menu_cursor_x <= button_x + button_w &&
                        *menu_cursor_y >= panel_y + 66.0f &&
                        *menu_cursor_y <= panel_y + 88.0f) {
                        *camera_sensitivity += 0.15f;
                        if (*camera_sensitivity > 2.5f) *camera_sensitivity = 2.5f;
                    } else if (*menu_cursor_x >= button_x &&
                        *menu_cursor_x <= button_x + button_w &&
                        *menu_cursor_y >= panel_y + 96.0f &&
                        *menu_cursor_y <= panel_y + 118.0f) {
                        *cheats_enabled = !*cheats_enabled;
                    } else if (*menu_cursor_x >= button_x &&
                        *menu_cursor_x <= button_x + button_w &&
                        *menu_cursor_y >= panel_y + 126.0f &&
                        *menu_cursor_y <= panel_y + 148.0f) {
                        *settings_open = 0;
                    }
                }
            }
            *previous_buttons = status.btns;
            return;
        }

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
                             CAMERA_TURN_RATE * (*camera_sensitivity) * FRAME_DELTA_SECONDS;
            float look_pitch = stick_axis(status.rjoy_v, 1) *
                               CAMERA_PITCH_RATE * (*camera_sensitivity) * FRAME_DELTA_SECONDS;
            player_look(player, -look_yaw, look_pitch);
            player_move_camera(player, world, forward, strafe,
                               FRAME_DELTA_SECONDS);
            if (pressed & PAD_CIRCLE) player_jump(player);
            if (pressed & PAD_L1) player_break_target(player, world);
            if (pressed & PAD_R1) player_place_target(player, world, *creative);
        }

        if ((pressed & PAD_SELECT) && *cheats_enabled) *creative = !*creative;
        if (pressed & PAD_L2) player_select_hotbar(player, -1);
        if (pressed & PAD_R2) player_select_hotbar(player, 1);
        *previous_buttons = status.btns;
    }
}

static int run_map_manager(int pad_open[PAD_COUNT], int *creative_mode)
{
    int selected = -1, delete_confirm = 0, create_creative = 0, i;
    u16 previous = 0xffff;

    for (i = 0; i < MAP_STORAGE_WORLD_COUNT; ++i)
        if (map_storage_world_exists(i)) { selected = i; break; }
    if (selected < 0) {
        if (!map_storage_create_world(0, "WORLD 01", 0)) return -1;
        selected = 0;
    }

    for (;;) {
        struct padButtonStatus status;
        u16 pressed;
        int state = padGetState(0, 0);

        scr_clear();
        scr_printf("MINECRAFT PS2 - DREAM EDITION\n");
        scr_printf("WORLD SELECT  (MAX 10 WORLDS)\n\n");
        for (i = 0; i < MAP_STORAGE_WORLD_COUNT; ++i) {
            MapStorageInfo info;
            if (map_storage_get_world_info(i, &info))
                scr_printf("%c %02d. %-23s  %s\n",
                    (i == selected) ? '>' : ' ', i + 1, info.name,
                    info.creative ? "CREATIVE" : "SURVIVAL");
            else
                scr_printf("  %02d. -- EMPTY --\n", i + 1);
        }
        scr_printf("\nD-PAD: SELECT   CROSS/START: PLAY\n");
        scr_printf("TRIANGLE: CREATE   SELECT: NEW MAP MODE (%s)\n",
                   create_creative ? "CREATIVE" : "SURVIVAL");
        scr_printf("SQUARE: DELETE SELECTED MAP\n");
        if (delete_confirm)
            scr_printf("\nDELETE THIS WORLD? CROSS=YES  CIRCLE=CANCEL\n");

        if (!pad_open[0] ||
            (state != PAD_STATE_STABLE && state != PAD_STATE_FINDCTP1)) {
            DelayThread(16000);
            continue;
        }
        if (padRead(0, 0, &status) == 0) {
            DelayThread(16000);
            continue;
        }
        pressed = (u16)(previous & (u16)~status.btns);
        previous = status.btns;

        if (delete_confirm) {
            if (pressed & PAD_CIRCLE) delete_confirm = 0;
            else if (pressed & PAD_CROSS) {
                (void)map_storage_delete_world(selected);
                delete_confirm = 0;
                selected = -1;
                for (i = 0; i < MAP_STORAGE_WORLD_COUNT; ++i)
                    if (map_storage_world_exists(i)) { selected = i; break; }
                if (selected < 0) {
                    if (!map_storage_create_world(0, "WORLD 01", 0)) return -1;
                    selected = 0;
                }
            }
        } else {
            if (pressed & PAD_UP) {
                for (i = 1; i <= MAP_STORAGE_WORLD_COUNT; ++i) {
                    int candidate = (selected - i + MAP_STORAGE_WORLD_COUNT) %
                                    MAP_STORAGE_WORLD_COUNT;
                    if (map_storage_world_exists(candidate)) {
                        selected = candidate;
                        break;
                    }
                }
            }
            if (pressed & PAD_DOWN) {
                for (i = 1; i <= MAP_STORAGE_WORLD_COUNT; ++i) {
                    int candidate = (selected + i) % MAP_STORAGE_WORLD_COUNT;
                    if (map_storage_world_exists(candidate)) {
                        selected = candidate;
                        break;
                    }
                }
            }
            if (pressed & PAD_SELECT) create_creative = !create_creative;
            if (pressed & PAD_TRIANGLE) {
                int free_slot = -1;
                char name[MAP_STORAGE_NAME_LENGTH + 1];
                for (i = 0; i < MAP_STORAGE_WORLD_COUNT; ++i)
                    if (!map_storage_world_exists(i)) { free_slot = i; break; }
                if (free_slot >= 0) {
                    snprintf(name, sizeof(name), "WORLD %02d", free_slot + 1);
                    if (map_storage_create_world(free_slot, name, create_creative))
                        selected = free_slot;
                }
            }
            if ((pressed & PAD_SQUARE) && map_storage_world_exists(selected))
                delete_confirm = 1;
            if ((pressed & (PAD_CROSS | PAD_START)) &&
                map_storage_select_world(selected)) {
                MapStorageInfo info;
                if (map_storage_get_world_info(selected, &info))
                    *creative_mode = info.creative;
                return selected;
            }
        }
        DelayThread(16000);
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
    int menu_open[PAD_COUNT] = {0, 0};
    int settings_open[PAD_COUNT] = {0, 0};
    int cheats_enabled[PAD_COUNT] = {0, 0};
    int autosave_frames = 0;
    float menu_cursor_x[PAD_COUNT] = {160.0f, 160.0f};
    float menu_cursor_y[PAD_COUNT] = {112.0f, 112.0f};
    float camera_sensitivity[PAD_COUNT] = {1.0f, 1.0f};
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

    if (map_storage_init()) {
        if (run_map_manager(pad_open, &creative[0]) < 0)
            scr_printf("USB map manager failed; using a temporary world.\n");
        creative[1] = creative[0];
    } else {
        scr_printf("USB storage unavailable; world changes are temporary.\n");
    }

    world_init(&game_world, 0, 0);
    player_init(&players[0], &game_world, 8, 8);
    player_init(&players[1], &game_world, 12, 8);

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
                &creative[port], &inventory_open[port],
                &menu_open[port], &settings_open[port],
                &menu_cursor_x[port], &menu_cursor_y[port],
                &camera_sensitivity[port], &cheats_enabled[port],
                (float)gs->Width / (float)player_count, (float)gs->Height,
                &game_world,
                &profiles, joined, name_editing, draft_names, selected_chars);
            if (!name_editing[port] && !menu_open[port])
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

        if (++autosave_frames >= 600) {
            if (map_storage_is_ready()) (void)map_storage_flush(&game_world);
            autosave_frames = 0;
        }

        voxel_renderer_draw(gs, &game_world, players,
                            creative, cheats_enabled, inventory_open, menu_open, settings_open,
                            menu_cursor_x, menu_cursor_y, camera_sensitivity,
                            draft_names, name_editing, selected_chars, player_count);
        DelayThread(16000);
    }
    return 0;
}
