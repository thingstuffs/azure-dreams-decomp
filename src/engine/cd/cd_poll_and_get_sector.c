#include "common.h"
#include "engine/cd.h"
#include "sdk/libcd.h"
#include "slus/data.h"
#include "engine/cd_commands.h"

/* Refreshes the CD position when sync returns 2 and returns its sector count. */
int cd_poll_and_get_sector(void) {
    if (CdSync(1, 0) == CdlComplete) {
        CdControl(CdlGetlocL, 0, cd_sector_position_result);
    }
    return CdPosToInt(cd_sector_position_result);
}
