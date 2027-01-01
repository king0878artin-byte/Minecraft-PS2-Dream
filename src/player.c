#include "player.h"

static int find_ground(const Chunk *chunk, int x, int z)
{
    return chunk_find_top_block(chunk, x, z);
}

void player_reset_position(Player *player, const Chunk *chunk, int x, int z)
{
    if (x < 1) x = 1;
    if (x > CHUNK_SIZE_X - 2) x = CHUNK_SIZE_X - 2;
    if (z < 1) z = 1;
    if (z > CHUNK_SIZE_Z - 2) z = CHUNK_SIZE_Z - 2;

    player->x = x;
    player->z = z;
    player->ground_y = find_ground(chunk, x, z);
}

void player_init(Player *player, const Chunk *chunk, int x, int z)
{
    int i;

    player->selected_hotbar = 0;
    player->inventory_cursor = HOTBAR_SLOT_COUNT;
    for (i = 0; i < INVENTORY_SLOT_COUNT; ++i) {
        player->inventory[i].item = BLOCK_AIR;
        player->inventory[i].count = 0;
    }

    player_reset_position(player, chunk, x, z);
}

void player_move(Player *player, const Chunk *chunk, int dx, int dz)
{
    int next_x = player->x + dx;
    int next_z = player->z + dz;
    int next_ground;

    if (next_x < 1 || next_x >= CHUNK_SIZE_X - 1 ||
        next_z < 1 || next_z >= CHUNK_SIZE_Z - 1) return;

    next_ground = find_ground(chunk, next_x, next_z);
    if (next_ground < 0) return;

    player->x = next_x;
    player->z = next_z;
    player->ground_y = next_ground;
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

int player_break_block(Player *player, Chunk *chunk)
{
    int y = chunk_find_top_block(chunk, player->x, player->z);
    u8 block;

    if (y <= 0) return 0;
    block = chunk_get_block(chunk, player->x, y, player->z);
    if (block == BLOCK_AIR || block == BLOCK_BEDROCK) return 0;

    /* Do not remove a block if the inventory cannot accept its drop. */
    if (!player_add_item(player, block, 1)) return 0;
    if (!chunk_set_block(chunk, player->x, y, player->z, BLOCK_AIR)) return 0;

    player->ground_y = chunk_find_top_block(chunk, player->x, player->z);
    return 1;
}

int player_place_selected(Player *player, Chunk *chunk, int creative)
{
    InventorySlot *slot = &player->inventory[player->selected_hotbar];
    int y = chunk_find_top_block(chunk, player->x, player->z) + 1;
    u8 block = slot->item;

    if (y < 1 || y >= CHUNK_SIZE_Y) return 0;

    if (creative) {
        if (block == BLOCK_AIR || block >= BLOCK_COUNT) block = BLOCK_DIRT;
    } else {
        if (slot->count == 0 || block == BLOCK_AIR) return 0;
    }

    if (!chunk_set_block(chunk, player->x, y, player->z, block)) return 0;

    if (!creative) {
        --slot->count;
        if (slot->count == 0) slot->item = BLOCK_AIR;
    }

    player->ground_y = y;
    return 1;
}
