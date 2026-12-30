#include "common.h"
#include "engine/audio.h"
#include "sdk/libcd.h"
#include "engine/cd_commands.h"

/* Reads the CD position when the sync status is 2 and converts the position to a sector number. */
int sound_get_cd_sector_position(void) {
    unsigned char cd_position[8];

    if (CdSync(CD_SYNC_POLL, NULL) == CdlComplete) {
        CdControl(CdlGetlocL, NULL, cd_position);
    }
    return CdPosToInt(cd_position);
}
