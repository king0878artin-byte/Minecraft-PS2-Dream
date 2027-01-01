#define NEWLIB_PORT_AWARE

#include "profiles.h"

#include <tamtypes.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <fileio.h>
#include <libmc.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#define PROFILE_FILE "mc0:/DREAMPRF.DAT"
#define PROFILE_MAGIC 0x44525046u
#define PROFILE_VERSION 1u

typedef struct {
    u32 magic;
    u32 version;
    char names[2][PROFILE_NAME_LENGTH + 1];
    u32 checksum;
} ProfileFile;

static u32 profile_checksum(const ProfileFile *file)
{
    const unsigned char *bytes = (const unsigned char *)file;
    u32 value = 2166136261u;
    unsigned int i;
    for (i = 0; i < sizeof(ProfileFile) - sizeof(file->checksum); ++i) {
        value ^= bytes[i];
        value *= 16777619u;
    }
    return value;
}

int profiles_init(void)
{
    int result;
    sceSifInitRpc(0);
    result = SifLoadModule("rom0:SIO2MAN", 0, NULL);
    if (result < 0) return 0;
    result = SifLoadModule("rom0:MCMAN", 0, NULL);
    if (result < 0) return 0;
    result = SifLoadModule("rom0:MCSERV", 0, NULL);
    if (result < 0) return 0;
    return mcInit(MC_TYPE_MC) >= 0;
}

int profiles_load(PlayerProfiles *profiles)
{
    ProfileFile file;
    int fd;
    int amount;

    if (!profiles) return 0;
    memset(profiles, 0, sizeof(*profiles));
    fd = open(PROFILE_FILE, O_RDONLY);
    if (fd < 0) return 0;
    amount = read(fd, &file, sizeof(file));
    close(fd);
    if (amount != (int)sizeof(file)) return 0;
    if (file.magic != PROFILE_MAGIC || file.version != PROFILE_VERSION)
        return 0;
    if (file.checksum != profile_checksum(&file)) return 0;

    memcpy(profiles->names, file.names, sizeof(profiles->names));
    profiles->names[0][PROFILE_NAME_LENGTH] = '\0';
    profiles->names[1][PROFILE_NAME_LENGTH] = '\0';
    return 1;
}

int profiles_save(const PlayerProfiles *profiles)
{
    ProfileFile file;
    int fd;
    int amount;

    if (!profiles) return 0;
    memset(&file, 0, sizeof(file));
    file.magic = PROFILE_MAGIC;
    file.version = PROFILE_VERSION;
    memcpy(file.names, profiles->names, sizeof(file.names));
    file.names[0][PROFILE_NAME_LENGTH] = '\0';
    file.names[1][PROFILE_NAME_LENGTH] = '\0';
    file.checksum = profile_checksum(&file);

    fd = open(PROFILE_FILE, O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0) return 0;
    amount = write(fd, &file, sizeof(file));
    close(fd);
    return amount == (int)sizeof(file);
}
