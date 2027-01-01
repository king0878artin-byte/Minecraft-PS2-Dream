#ifndef DREAM_PLAYER_H
#define DREAM_PLAYER_H

#include "world.h"

#define INVENTORY_SLOT_COUNT 36
#define HOTBAR_SLOT_COUNT 9
#define ITEM_STACK_LIMIT 64

typedef struct {
    u8 item;
    u8 count;
} InventorySlot;

typedef struct {
    int x;
    int z;
    int ground_y;
    u8 selected_hotbar;
    u8 inventory_cursor;
    InventorySlot inventory[INVENTORY_SLOT_COUNT];
} Player;

void player_init(Player *player, const Chunk *chunk, int x, int z);
void player_reset_position(Player *player, const Chunk *chunk, int x, int z);
void player_move(Player *player, const Chunk *chunk, int dx, int dz);
void player_select_hotbar(Player *player, int direction);
void player_move_inventory_cursor(Player *player, int dx, int dy);
void player_swap_inventory_slots(Player *player, int first, int second);
int player_add_item(Player *player, u8 item, int count);
int player_break_block(Player *player, Chunk *chunk);
int player_place_selected(Player *player, Chunk *chunk, int creative);

#endif
