#include "player.h"

#define PLAYER_JUMP_SPEED 6.5f
#define PLAYER_GRAVITY 18.0f
#define PLAYER_MAX_STEP_SECONDS 0.05f

static int find_ground(const World *world, s32 x, s32 z)
{
    return world_find_top_block(world, x, z);
}

void player_reset_position(Player *player, const World *world, s32 x, s32 z)
{
    player->x = x;
    player->z = z;
    player->ground_y = find_ground(world, x, z);
    player->y = (float)(player->ground_y + 1);
    player->vertical_velocity = 0.0f;
    player->grounded = 1;
    player->facing = 0;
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
    if (dx > 0) player->facing = 1;
    else if (dx < 0) player->facing = 3;
    else if (dz > 0) player->facing = 2;
    else if (dz < 0) player->facing = 0;
    if (next_ground < 0) return;
    player->x = next_x;
    player->z = next_z;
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
    int distance, y;
    s32 dx = 0, dz = 0;
    if (player->facing == 0) dz = -1;
    else if (player->facing == 1) dx = 1;
    else if (player->facing == 2) dz = 1;
    else dx = -1;

    for (distance = 1; distance <= PLAYER_REACH_BLOCKS; ++distance) {
        s32 x = player->x + dx * distance;
        s32 z = player->z + dz * distance;
        for (y = player->ground_y + 2; y >= player->ground_y - 1; --y) {
            u8 block = world_get_block(world, x, y, z);
            if (block != BLOCK_AIR && block != BLOCK_BEDROCK) {
                if (target_x) *target_x = x;
                if (target_y) *target_y = y;
                if (target_z) *target_z = z;
                return 1;
            }
        }
    }
    return 0;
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
    s32 x, z;
    int y;
    u8 block = slot->item;
    if (!player_get_target(player, world, &x, &y, &z)) return 0;
    ++y;
    if (y >= CHUNK_SIZE_Y || world_get_block(world, x, y, z) != BLOCK_AIR) return 0;
    if (creative) {
        if (block == BLOCK_AIR || block >= BLOCK_COUNT) block = BLOCK_DIRT;
    } else if (slot->count == 0 || block == BLOCK_AIR) return 0;
    if (!world_set_block(world, x, y, z, block)) return 0;
    if (!creative) {
        --slot->count;
        if (slot->count == 0) slot->item = BLOCK_AIR;
    }
    return 1;
}
