#include <assert.h>
#include <stdio.h>
#include "world.h"
#include "player.h"
#include "mesh.h"

typedef struct {
    int target_east_face_seen;
    int front_face_seen;
} FaceProbe;

static void probe_face(const VoxelFace *face, void *user_data)
{
    FaceProbe *probe = (FaceProbe *)user_data;
    if (face->x == 15 && face->y == 20 && face->z == 8 &&
        face->direction == 2) probe->target_east_face_seen = 1;
    if (face->x == 12 && face->y == 20 && face->z == 8 &&
        face->direction == 3) probe->front_face_seen = 1;
}

static void test_chunk_boundary_face_culling(void)
{
    World world;
    const Chunk *left;
    FaceProbe probe;
    world_init(&world, 0, 0);
    assert(world_set_block(&world, 15, 20, 8, BLOCK_STONE));
    assert(world_set_block(&world, 16, 20, 8, BLOCK_STONE));
    left = world_find_chunk_const(&world, 0, 0);
    assert(left != 0);
    probe.target_east_face_seen = 0;
    world_build_visible_faces(&world, left, probe_face, &probe);
    assert(probe.target_east_face_seen == 0);

    assert(world_set_block(&world, 16, 20, 8, BLOCK_AIR));
    probe.target_east_face_seen = 0;
    world_build_visible_faces(&world, left, probe_face, &probe);
    assert(probe.target_east_face_seen == 1);
}

static void test_deterministic_generation(void)
{
    Chunk a, b;
    int i, ores = 0, planks = 0, cave_air = 0;
    chunk_generate(&a, 0, 0);
    chunk_generate(&b, 0, 0);
    for (i = 0; i < CHUNK_VOLUME; ++i) {
        assert(a.blocks[i] == b.blocks[i]);
        if (a.blocks[i] >= BLOCK_COAL_ORE && a.blocks[i] <= BLOCK_DIAMOND_ORE) ++ores;
        if (a.blocks[i] == BLOCK_PLANKS) ++planks;
    }
    for (i = 2; i < 24; ++i) {
        int x, z;
        for (z = 0; z < CHUNK_SIZE_Z; ++z)
            for (x = 0; x < CHUNK_SIZE_X; ++x)
                if (chunk_get_block(&a, x, i, z) == BLOCK_AIR) ++cave_air;
    }
    assert(ores > 0 && planks > 0 && cave_air > 0);
    assert(chunk_get_block(&a, 0, 0, 0) == BLOCK_BEDROCK);
}

static void test_streaming_cache(void)
{
    World world;
    const Chunk *chunk;
    int i;
    world_init(&world, 0, 0);
    assert(world.initialized);
    assert(world_find_chunk_const(&world, -1, -1) != 0);
    assert(world_find_chunk_const(&world, 1, 1) != 0);
    assert(world_get_block(&world, -1, 0, -1) == BLOCK_BEDROCK);
    assert(world_update_center(&world, 0, 0) == 0);

    chunk = world_find_chunk_const(&world, 0, 0);
    assert(chunk != 0);
    assert(world_set_block(&world, 8, 20, 8, BLOCK_DIAMOND_ORE));
    assert(world_get_block(&world, 8, 20, 8) == BLOCK_DIAMOND_ORE);

    world_update_center(&world, 1, 0);
    assert(world_find_chunk_const(&world, 2, 0) != 0);
    assert(world_find_chunk_const(&world, -2, 0) == 0);
    assert(world_get_block(&world, 8, 20, 8) == BLOCK_DIAMOND_ORE);

    world_update_center(&world, 100, -100);
    assert(world_find_chunk_const(&world, 100, -100) != 0);
    assert(world_find_chunk_const(&world, 97, -100) == 0);
    for (i = 0; i < WORLD_CACHE_COUNT; ++i) {
        int dx = (int)(world.chunks[i].chunk_x - world.center_chunk_x);
        int dz = (int)(world.chunks[i].chunk_z - world.center_chunk_z);
        assert(dx >= -WORLD_CACHE_RADIUS && dx <= WORLD_CACHE_RADIUS &&
               dz >= -WORLD_CACHE_RADIUS && dz <= WORLD_CACHE_RADIUS);
    }
}

static void test_player_jump_and_gravity(void)
{
    World world;
    Player player;
    int frames;
    world_init(&world, 0, 0);
    player_init(&player, &world, 8, 8);
    assert(player.grounded);
    assert(player.y == (float)(player.ground_y + 1));

    player_jump(&player);
    assert(!player.grounded);
    assert(player.vertical_velocity > 0.0f);
    player_jump(&player);
    assert(player.vertical_velocity > 0.0f);

    for (frames = 0; frames < 120; ++frames)
        player_update_physics(&player, 0.016f);

    assert(player.grounded);
    assert(player.y == (float)(player.ground_y + 1));
    assert(player.vertical_velocity == 0.0f);
}


static void test_directional_block_targeting(void)
{
    World world;
    Player player;
    s32 tx, tz;
    int ty, clear_y;
    world_init(&world, 0, 0);
    player_init(&player, &world, 8, 8);
    player_move(&player, &world, 0, -1);
    assert(player.facing == 0);
    /* Remove the higher natural terrain in front so this test has one target. */
    for (clear_y = player.ground_y + 2; clear_y < CHUNK_SIZE_Y; ++clear_y)
        assert(world_set_block(&world, 8, clear_y, 6, BLOCK_AIR));
    assert(world_set_block(&world, 8, player.ground_y + 2, 6, BLOCK_STONE));
    assert(player_get_target(&player, &world, &tx, &ty, &tz));
    assert(tx == 8 && ty == player.ground_y + 2 && tz == 6);
    assert(player_break_target(&player, &world));
    assert(world_get_block(&world, 8, ty, 6) == BLOCK_AIR);
}



static void test_view_cone_culling(void)
{
    World world;
    VoxelView view;
    FaceProbe probe;
    const Chunk *chunk;

    world_init(&world, 0, 0);
    assert(world_set_block(&world, 12, 20, 8, BLOCK_STONE));
    assert(world_set_block(&world, 4, 20, 8, BLOCK_STONE));
    chunk = world_find_chunk_const(&world, 0, 0);
    assert(chunk != 0);

    view.x = 8.5f;
    view.y = 20.5f;
    view.z = 8.5f;
    view.forward_x = 1.0f;
    view.forward_y = 0.0f;
    view.forward_z = 0.0f;
    view.max_distance = 6.0f;
    view.cos_half_fov = 0.2f;
    view.occlusion_culling = 0;
    probe.target_east_face_seen = 0;
    probe.front_face_seen = 0;

    world_build_visible_faces_view(&world, chunk, &view, probe_face, &probe);
    assert(probe.front_face_seen == 1);
}

static void test_wall_occlusion_ray(void)
{
    World world;
    world_init(&world, 0, 0);

    /* Clear the ray corridor, then verify that an opaque voxel blocks it. */
    assert(world_set_block(&world, 6, 20, 8, BLOCK_AIR));
    assert(!world_ray_is_occluded(&world,
        2.5f, 20.5f, 8.5f, 10.51f, 20.5f, 8.5f));

    assert(world_set_block(&world, 6, 20, 8, BLOCK_STONE));
    assert(world_ray_is_occluded(&world,
        2.5f, 20.5f, 8.5f, 10.51f, 20.5f, 8.5f));

    /* Foliage is non-opaque so the ray is not stopped by leaves. */
    assert(world_set_block(&world, 6, 20, 8, BLOCK_LEAVES));
    assert(!world_ray_is_occluded(&world,
        2.5f, 20.5f, 8.5f, 10.51f, 20.5f, 8.5f));
}


static void test_two_player_state_is_independent(void)
{
    World world;
    Player first, second;
    float second_x, second_z;
    float second_yaw, second_pitch;

    world_init(&world, 0, 0);
    player_init(&first, &world, 8, 8);
    player_init(&second, &world, 12, 8);

    second_x = second.pos_x;
    second_z = second.pos_z;
    second_yaw = second.yaw;
    second_pitch = second.pitch;

    player_look(&first, 0.25f, 0.10f);
    player_move_camera(&first, &world, 1.0f, 0.0f, 0.01f);
    assert(first.pos_z < 8.5f);
    assert(second.pos_x == second_x && second.pos_z == second_z);
    assert(second.yaw == second_yaw && second.pitch == second_pitch);

    assert(player_add_item(&first, BLOCK_DIAMOND_ORE, 3));
    assert(first.inventory[0].item == BLOCK_DIAMOND_ORE);
    assert(first.inventory[0].count == 3);
    assert(second.inventory[0].count == 0);
}


static void test_camera_orientation_and_coop(void)
{
    World world;
    Player first, second;
    float fx, fy, fz;
    float second_x, second_z, second_yaw;

    world_init(&world, 0, 0);
    player_init(&first, &world, 8, 8);
    player_init(&second, &world, 12, 8);

    player_get_camera_forward(&first, &fx, &fy, &fz);
    assert(fx > -0.001f && fx < 0.001f);
    assert(fy > -0.001f && fy < 0.001f);
    assert(fz < -0.99f);

    second_x = second.pos_x;
    second_z = second.pos_z;
    second_yaw = second.yaw;

    player_look(&first, 0.25f, 0.10f);
    player_move_camera(&first, &world, 1.0f, 0.0f, 0.01f);
    assert(first.pos_z < 8.5f);
    assert(second.pos_x == second_x && second.pos_z == second_z);
    assert(second.yaw == second_yaw);

    assert(player_add_item(&first, BLOCK_DIAMOND_ORE, 3));
    assert(first.inventory[0].item == BLOCK_DIAMOND_ORE);
    assert(first.inventory[0].count == 3);
    assert(second.inventory[0].count == 0);
}

static void test_inventory_and_player(void)
{
    World world;
    Player player;
    int i;
    world_init(&world, 0, 0);
    player_init(&player, &world, 8, 8);
    for (i = 0; i < INVENTORY_SLOT_COUNT; ++i)
        assert(player.inventory[i].count == 0);

    assert(player_add_item(&player, BLOCK_DIRT, 65));
    assert(player.inventory[0].count == 64 && player.inventory[1].count == 1);
    player_swap_inventory_slots(&player, 0, 1);
    assert(player.inventory[0].count == 1 && player.inventory[1].count == 64);
    player_reset_position(&player, &world, 8, 8);
    assert(player.inventory[0].count == 1);

    assert(player_place_selected(&player, &world, 0));
    assert(player.inventory[0].count == 0);
    assert(player_break_block(&player, &world));
    assert(player.inventory[0].count == 1);
    player_move(&player, &world, 20, 0);
    assert(player.x == 28);
    world_update_center(&world, 1, 0);
    player_move(&player, &world, 1, 0);
    assert(player.x == 29);
}

int main(void)
{
    test_chunk_boundary_face_culling();
    test_deterministic_generation();
    test_streaming_cache();
    test_player_jump_and_gravity();
    test_directional_block_targeting();
    test_view_cone_culling();
    test_wall_occlusion_ray();
    test_camera_orientation_and_coop();
    test_inventory_and_player();
    puts("World, streaming, inventory, physics, targeting and occlusion tests passed.");
    return 0;
}
