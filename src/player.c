#include "player.h"

static int find_ground(const Chunk *chunk, int x, int z)
{
    return chunk_find_top_block(chunk, x, z);
}

void player_init(Player *player, const Chunk *chunk, int x, int z)
{
    int i;

    if (x < 1) x = 1;
    if (x > CHUNK_SIZE_X - 2) x = CHUNK_SIZE_X - 2;
    if (z < 1) z = 1;
    if (z > CHUNK_SIZE_Z - 2) z = CHUNK_SIZE_Z - 2;

    player->x = x;
    player->z = z;
    player->ground_y = find_ground(chunk, x, z);
    player->selected_hotbar = 0;

    /* Survival begins with an empty inventory: no free starter blocks. */
    for (i = 0; i < INVENTORY_SLOT_COUNT; ++i) {
        player->inventory[i].item = BLOCK_AIR;
        player->inventory[i].count = 0;
    }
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

int player_add_item(Player *player, u8 item, int count)
{
    int i;

    if (item == BLOCK_AIR || item >= BLOCK_COUNT || count <= 0) return 0;

    /* First fill matching stacks, including stacks in the hotbar. */
    for (i = 0; i < INVENTORY_SLOT_COUNT && count > 0; ++i) {
        InventorySlot *slot = &player->inventory[i];
        if (slot->item == item && slot->count < ITEM_STACK_LIMIT) {
            int room = ITEM_STACK_LIMIT - slot->count;
            int amount = count < room ? count : room;
            slot->count = (u8)(slot->count + amount);
            count -= amount;
        }
    }

    /* Then use empty slots. Any remainder is left uncollected. */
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
    if (block == BLOCK_AIR) return 0;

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
        /* Creative can place any basic block type, even from an empty slot. */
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
