#ifndef DREAM_PLAYER_H
#define DREAM_PLAYER_H

#include "world.h"

#define INVENTORY_SLOT_COUNT 36
#define HOTBAR_SLOT_COUNT 9
#define ITEM_STACK_LIMIT 64
#define PLAYER_REACH_BLOCKS 5

typedef struct { u8 item; u8 count; } InventorySlot;

typedef struct {
    s32 x;
    s32 z;
    int ground_y;
    float y;
    float vertical_velocity;
    u8 grounded;
    u8 facing; /* 0 north, 1 east, 2 south, 3 west */
    u8 selected_hotbar;
    u8 inventory_cursor;
    InventorySlot inventory[INVENTORY_SLOT_COUNT];
} Player;

void player_init(Player *player, const World *world, s32 x, s32 z);
void player_reset_position(Player *player, const World *world, s32 x, s32 z);
void player_move(Player *player, const World *world, int dx, int dz);
void player_jump(Player *player);
void player_update_physics(Player *player, float delta_seconds);
int player_get_target(const Player *player, const World *world, s32 *target_x, int *target_y, s32 *target_z);
int player_break_target(Player *player, World *world);
int player_place_target(Player *player, World *world, int creative);
void player_select_hotbar(Player *player, int direction);
void player_move_inventory_cursor(Player *player, int dx, int dy);
void player_swap_inventory_slots(Player *player, int first, int second);
int player_add_item(Player *player, u8 item, int count);
int player_break_block(Player *player, World *world);
int player_place_selected(Player *player, World *world, int creative);

#endif
