#ifndef DREAM_PROFILES_H
#define DREAM_PROFILES_H

#define PROFILE_NAME_LENGTH 16

typedef struct {
    char names[2][PROFILE_NAME_LENGTH + 1];
} PlayerProfiles;

/* Reads and writes mc0:/DREAMPRF.DAT. Returns 1 on success. */
int profiles_init(void);
int profiles_load(PlayerProfiles *profiles);
int profiles_save(const PlayerProfiles *profiles);

#endif
