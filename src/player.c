#include "player.h"

#include <math.h>

#define PLAYER_PI 3.14159265358979323846f
#define PLAYER_TWO_PI 6.28318530717958647692f
#define PLAYER_JUMP_SPEED 6.5f
#define PLAYER_GRAVITY 18.0f
#define PLAYER_MAX_STEP_SECONDS 0.05f
#define PLAYER_MOVE_SPEED 4.0f
#define PLAYER_LOOK_SPEED 2.0f
#define PLAYER_PITCH_LIMIT 1.30f
#define PLAYER_RAY_STEP 0.10f

static s32 floor_float(float value)
{
    s32 result = (s32)value;
    if ((float)result > value) --result;
    return result;
}

static int find_ground(const World *world, s32 x, s32 z)
{
    return world_find_top_block(world, x, z);
}

static int get_target_and_place(
    const Player *player, const World *world,
    s32 *target_x, int *target_y, s32 *target_z,
    s32 *place_x, int *place_y, s32 *place_z)
{
    float forward_x, forward_y, forward_z;
    float eye_x = player->pos_x;
    float eye_y = player->y + PLAYER_EYE_HEIGHT;
    float eye_z = player->pos_z;
    s32 previous_x = floor_float(eye_x);
    s32 previous_y = floor_float(eye_y);
    s32 previous_z = floor_float(eye_z);
    int step;

    player_get_camera_forward(player, &forward_x, &forward_y, &forward_z);

    for (step = 1; step <= (int)(PLAYER_REACH_BLOCKS / PLAYER_RAY_STEP); ++step) {
        float distance = (float)step * PLAYER_RAY_STEP;
        s32 x = floor_float(eye_x + forward_x * distance);
        s32 y = floor_float(eye_y + forward_y * distance);
        s32 z = floor_float(eye_z + forward_z * distance);
        u8 block;

        if (x == previous_x && y == previous_y && z == previous_z) continue;

        block = world_get_block(world, x, (int)y, z);
        if (block != BLOCK_AIR && block != BLOCK_BEDROCK) {
            if (target_x) *target_x = x;
            if (target_y) *target_y = (int)y;
            if (target_z) *target_z = z;
            if (place_x) *place_x = previous_x;
            if (place_y) *place_y = (int)previous_y;
            if (place_z) *place_z = previous_z;
            return 1;
        }

        previous_x = x;
        previous_y = y;
        previous_z = z;
    }
    return 0;
}

void player_reset_position(Player *player, const World *world, s32 x, s32 z)
{
    player->x = x;
    player->z = z;
    player->pos_x = (float)x + 0.5f;
    player->pos_z = (float)z + 0.5f;
    player->ground_y = find_ground(world, x, z);
    player->y = (float)(player->ground_y + 1);
    player->vertical_velocity = 0.0f;
    player->grounded = 1;
    player->facing = 0;
    player->yaw = PLAYER_PI; /* Start facing toward negative Z. */
    player->pitch = 0.0f;
}

void player_init(Player *player, const World *world, s32 x, s32 z)
{
    int i;
    player->selected_hotbar = 0;
    player->inventory_cursor = HOTBAR_SLOT_COUNT;
    for (i = 0; i < INVENTORY_SLOT_COUNT; ++i) {
        player->inventory[i].item = BLOCK_AIR;
        player->inventory[i].count = 0;
    }
    player_reset_position(player, world, x, z);
}

void player_move(Player *player, const World *world, int dx, int dz)
{
    s32 next_x = player->x + dx;
    s32 next_z = player->z + dz;
    int next_ground = find_ground(world, next_x, next_z);

    if (dx > 0) {
        player->facing = 1;
        player->yaw = PLAYER_PI * 0.5f;
    } else if (dx < 0) {
        player->facing = 3;
        player->yaw = -PLAYER_PI * 0.5f;
    } else if (dz > 0) {
        player->facing = 2;
        player->yaw = 0.0f;
    } else if (dz < 0) {
        player->facing = 0;
        player->yaw = PLAYER_PI;
    }

    if (next_ground < 0 || next_ground > player->ground_y + 1) return;
    if (world_get_block(world, next_x, next_ground + 1, next_z) != BLOCK_AIR ||
        world_get_block(world, next_x, next_ground + 2, next_z) != BLOCK_AIR)
        return;

    player->x = next_x;
    player->z = next_z;
    player->pos_x = (float)next_x + 0.5f;
    player->pos_z = (float)next_z + 0.5f;
    player->ground_y = next_ground;
    if (player->grounded) player->y = (float)(next_ground + 1);
}

void player_look(Player *player, float yaw_delta, float pitch_delta)
{
    player->yaw += yaw_delta;
    while (player->yaw > PLAYER_PI) player->yaw -= PLAYER_TWO_PI;
    while (player->yaw < -PLAYER_PI) player->yaw += PLAYER_TWO_PI;

    player->pitch += pitch_delta;
    if (player->pitch > PLAYER_PITCH_LIMIT) player->pitch = PLAYER_PITCH_LIMIT;
    if (player->pitch < -PLAYER_PITCH_LIMIT) player->pitch = -PLAYER_PITCH_LIMIT;
}

void player_get_camera_forward(const Player *player,
                               float *forward_x, float *forward_y, float *forward_z)
{
    float cosine_pitch = cosf(player->pitch);
    if (forward_x) *forward_x = sinf(player->yaw) * cosine_pitch;
    if (forward_y) *forward_y = sinf(player->pitch);
    if (forward_z) *forward_z = cosf(player->yaw) * cosine_pitch;
}

void player_move_camera(Player *player, const World *world,
                        float forward, float strafe, float delta_seconds)
{
    float length2;
    float dx, dz;
    float next_x, next_z;
    s32 cell_x, cell_z;
    int next_ground;

    if (delta_seconds <= 0.0f) return;
    if (delta_seconds > PLAYER_MAX_STEP_SECONDS)
        delta_seconds = PLAYER_MAX_STEP_SECONDS;

    length2 = forward * forward + strafe * strafe;
    if (length2 > 1.0f) {
        float inverse_length = 1.0f / sqrtf(length2);
        forward *= inverse_length;
        strafe *= inverse_length;
    }

    dx = (sinf(player->yaw) * forward + cosf(player->yaw) * strafe) *
         PLAYER_MOVE_SPEED * delta_seconds;
    dz = (cosf(player->yaw) * forward - sinf(player->yaw) * strafe) *
         PLAYER_MOVE_SPEED * delta_seconds;
    next_x = player->pos_x + dx;
    next_z = player->pos_z + dz;
    cell_x = floor_float(next_x);
    cell_z = floor_float(next_z);

    if (cell_x == player->x && cell_z == player->z) {
        player->pos_x = next_x;
        player->pos_z = next_z;
        return;
    }

    next_ground = find_ground(world, cell_x, cell_z);
    if (next_ground < 0 || next_ground > player->ground_y + 1) return;
    if (world_get_block(world, cell_x, next_ground + 1, cell_z) != BLOCK_AIR ||
        world_get_block(world, cell_x, next_ground + 2, cell_z) != BLOCK_AIR)
        return;

    player->pos_x = next_x;
    player->pos_z = next_z;
    player->x = cell_x;
    player->z = cell_z;
    player->ground_y = next_ground;
    if (player->grounded) player->y = (float)(next_ground + 1);
}

void player_jump(Player *player)
{
    if (!player->grounded) return;
    player->vertical_velocity = PLAYER_JUMP_SPEED;
    player->grounded = 0;
}

void player_update_physics(Player *player, float delta_seconds)
{
    float next_y;
    float floor_y;

    if (delta_seconds <= 0.0f) return;
    if (delta_seconds > PLAYER_MAX_STEP_SECONDS)
        delta_seconds = PLAYER_MAX_STEP_SECONDS;

    if (player->grounded) {
        player->y = (float)(player->ground_y + 1);
        player->vertical_velocity = 0.0f;
        return;
    }

    player->vertical_velocity -= PLAYER_GRAVITY * delta_seconds;
    next_y = player->y + player->vertical_velocity * delta_seconds;
    floor_y = (float)(player->ground_y + 1);

    if (next_y <= floor_y) {
        player->y = floor_y;
        player->vertical_velocity = 0.0f;
        player->grounded = 1;
    } else {
        player->y = next_y;
    }
}

void player_select_hotbar(Player *player, int direction)
{
    int selected = (int)player->selected_hotbar + direction;
    if (selected < 0) selected = HOTBAR_SLOT_COUNT - 1;
    if (selected >= HOTBAR_SLOT_COUNT) selected = 0;
    player->selected_hotbar = (u8)selected;
}

void player_move_inventory_cursor(Player *player, int dx, int dy)
{
    int cursor = (int)player->inventory_cursor;
    int row = (cursor - HOTBAR_SLOT_COUNT) / HOTBAR_SLOT_COUNT;
    int col = (cursor - HOTBAR_SLOT_COUNT) % HOTBAR_SLOT_COUNT;
    col += dx;
    row += dy;
    if (col < 0) col = 0;
    if (col >= HOTBAR_SLOT_COUNT) col = HOTBAR_SLOT_COUNT - 1;
    if (row < 0) row = 0;
    if (row > 2) row = 2;
    player->inventory_cursor = (u8)(HOTBAR_SLOT_COUNT + row * HOTBAR_SLOT_COUNT + col);
}

void player_swap_inventory_slots(Player *player, int first, int second)
{
    InventorySlot temporary;
    if (first < 0 || first >= INVENTORY_SLOT_COUNT ||
        second < 0 || second >= INVENTORY_SLOT_COUNT || first == second) return;
    temporary = player->inventory[first];
    player->inventory[first] = player->inventory[second];
    player->inventory[second] = temporary;
}

int player_add_item(Player *player, u8 item, int count)
{
    int i;
    if (item == BLOCK_AIR || item >= BLOCK_COUNT || count <= 0) return 0;
    for (i = 0; i < INVENTORY_SLOT_COUNT && count > 0; ++i) {
        InventorySlot *slot = &player->inventory[i];
        if (slot->item == item && slot->count < ITEM_STACK_LIMIT) {
            int room = ITEM_STACK_LIMIT - slot->count;
            int amount = count < room ? count : room;
            slot->count = (u8)(slot->count + amount);
            count -= amount;
        }
    }
    for (i = 0; i < INVENTORY_SLOT_COUNT && count > 0; ++i) {
        InventorySlot *slot = &player->inventory[i];
        if (slot->count == 0) {
            int amount = count < ITEM_STACK_LIMIT ? count : ITEM_STACK_LIMIT;
            slot->item = item;
            slot->count = (u8)amount;
            count -= amount;
        }
    }
    return count == 0;
}

int player_break_block(Player *player, World *world)
{
    int y = world_find_top_block(world, player->x, player->z);
    u8 block;
    if (y <= 0) return 0;
    block = world_get_block(world, player->x, y, player->z);
    if (block == BLOCK_AIR || block == BLOCK_BEDROCK) return 0;
    if (!player_add_item(player, block, 1)) return 0;
    if (!world_set_block(world, player->x, y, player->z, BLOCK_AIR)) return 0;
    player->ground_y = world_find_top_block(world, player->x, player->z);
    if (player->grounded) player->y = (float)(player->ground_y + 1);
    return 1;
}

int player_place_selected(Player *player, World *world, int creative)
{
    InventorySlot *slot = &player->inventory[player->selected_hotbar];
    int y = world_find_top_block(world, player->x, player->z) + 1;
    u8 block = slot->item;
    if (y < 1 || y >= CHUNK_SIZE_Y) return 0;
    if (creative) {
        if (block == BLOCK_AIR || block >= BLOCK_COUNT) block = BLOCK_DIRT;
    } else if (slot->count == 0 || block == BLOCK_AIR) return 0;

    if (!world_set_block(world, player->x, y, player->z, block)) return 0;
    if (!creative) {
        --slot->count;
        if (slot->count == 0) slot->item = BLOCK_AIR;
    }
    player->ground_y = y;
    if (player->grounded) player->y = (float)(y + 1);
    return 1;
}

int player_get_target(const Player *player, const World *world,
                      s32 *target_x, int *target_y, s32 *target_z)
{
    return get_target_and_place(player, world,
        target_x, target_y, target_z, 0, 0, 0);
}

int player_break_target(Player *player, World *world)
{
    s32 x, z;
    int y;
    u8 block;
    if (!player_get_target(player, world, &x, &y, &z)) return 0;
    block = world_get_block(world, x, y, z);
    if (!player_add_item(player, block, 1)) return 0;
    return world_set_block(world, x, y, z, BLOCK_AIR);
}

int player_place_target(Player *player, World *world, int creative)
{
    InventorySlot *slot = &player->inventory[player->selected_hotbar];
    s32 target_x, target_z, place_x, place_z;
    int target_y, place_y;
    u8 block = slot->item;

    if (!get_target_and_place(player, world,
            &target_x, &target_y, &target_z, &place_x, &place_y, &place_z))
        return 0;
    (void)target_x;
    (void)target_y;
    (void)target_z;

    if (place_y < 1 || place_y >= CHUNK_SIZE_Y ||
        world_get_block(world, place_x, place_y, place_z) != BLOCK_AIR)
        return 0;
    if (creative) {
        if (block == BLOCK_AIR || block >= BLOCK_COUNT) block = BLOCK_DIRT;
    } else if (slot->count == 0 || block == BLOCK_AIR) return 0;
    if (!world_set_block(world, place_x, place_y, place_z, block)) return 0;
    if (!creative) {
        --slot->count;
        if (slot->count == 0) slot->item = BLOCK_AIR;
    }
    return 1;
}
