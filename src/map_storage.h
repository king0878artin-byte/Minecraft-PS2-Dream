#ifndef DREAM_MAP_STORAGE_H
#define DREAM_MAP_STORAGE_H

#include "world.h"

#define MAP_STORAGE_WORLD_COUNT 10
#define MAP_STORAGE_NAME_LENGTH 23

typedef struct {
    char name[MAP_STORAGE_NAME_LENGTH + 1];
    int creative;
    int valid;
} MapStorageInfo;

/* Uses the mass: device already exposed by the uLaunchELF/PS2 IOP environment. */
int map_storage_init(void);
int map_storage_is_ready(void);
int map_storage_world_exists(int slot);
int map_storage_create_world(int slot, const char *name, int creative);
int map_storage_delete_world(int slot);
int map_storage_get_world_info(int slot, MapStorageInfo *info);
int map_storage_select_world(int slot);
int map_storage_load_chunk(Chunk *chunk, s32 chunk_x, s32 chunk_z);
int map_storage_save_chunk(Chunk *chunk);
int map_storage_flush(World *world);

#endif
