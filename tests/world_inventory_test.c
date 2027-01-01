#include <assert.h>
#include <stdio.h>

#include "world.h"
#include "player.h"

static void test_deterministic_generation(void)
{
    Chunk first;
    Chunk second;
    int i;
    int cave_air = 0;
    int ore_blocks = 0;
    int plank_blocks = 0;

    chunk_generate(&first, 0, 0);
    chunk_generate(&second, 0, 0);

    assert(first.chunk_x == second.chunk_x);
    assert(first.chunk_z == second.chunk_z);
    for (i = 0; i < CHUNK_VOLUME; ++i) {
        assert(first.blocks[i] == second.blocks[i]);
        if (first.blocks[i] >= BLOCK_COAL_ORE &&
            first.blocks[i] <= BLOCK_DIAMOND_ORE) ++ore_blocks;
        if (first.blocks[i] == BLOCK_PLANKS) ++plank_blocks;
    }

    assert(chunk_get_block(&first, 0, 0, 0) == BLOCK_BEDROCK);
    assert(chunk_find_top_block(&first, 8, 8) >= 0);
    assert(ore_blocks > 0);
    assert(plank_blocks > 0);

    for (i = 2; i < 24; ++i) {
        int z, x;
        for (z = 0; z < CHUNK_SIZE_Z; ++z) {
            for (x = 0; x < CHUNK_SIZE_X; ++x) {
                if (chunk_get_block(&first, x, i, z) == BLOCK_AIR) {
                    ++cave_air;
                }
            }
        }
    }
    assert(cave_air > 0);
}

static void test_block_bounds(void)
{
    Chunk chunk;

    chunk_generate(&chunk, 3, -2);
    assert(chunk_set_block(&chunk, 1, 1, 1, BLOCK_DIAMOND_ORE));
    assert(chunk_get_block(&chunk, 1, 1, 1) == BLOCK_DIAMOND_ORE);
    assert(!chunk_set_block(&chunk, -1, 1, 1, BLOCK_STONE));
    assert(!chunk_set_block(&chunk, 1, CHUNK_SIZE_Y, 1, BLOCK_STONE));
    assert(!chunk_set_block(&chunk, 1, 1, 1, BLOCK_COUNT));
}

static void test_inventory_and_placement(void)
{
    Chunk chunk;
    Player player;
    int i;

    chunk_generate(&chunk, 0, 0);
    player_init(&player, &chunk, 8, 8);

    for (i = 0; i < INVENTORY_SLOT_COUNT; ++i) {
        assert(player.inventory[i].count == 0);
        assert(player.inventory[i].item == BLOCK_AIR);
    }

    assert(player_add_item(&player, BLOCK_DIRT, 65));
    assert(player.inventory[0].count == 64);
    assert(player.inventory[1].count == 1);

    player_swap_inventory_slots(&player, 0, 1);
    assert(player.inventory[0].count == 1);
    assert(player.inventory[1].count == 64);

    player_reset_position(&player, &chunk, 8, 8);
    assert(player.inventory[0].count == 1);
    assert(player.inventory[1].count == 64);

    assert(player_place_selected(&player, &chunk, 0));
    assert(player.inventory[0].count == 0);
    assert(player.inventory[0].item == BLOCK_AIR);

    assert(player_break_block(&player, &chunk));
    assert(player.inventory[0].count == 1);
    assert(player.inventory[0].item == BLOCK_DIRT);
}

int main(void)
{
    test_deterministic_generation();
    test_block_bounds();
    test_inventory_and_placement();
    puts("World and inventory tests passed.");
    return 0;
}
