#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/globals.h"


/* Returns encounter_cd_ready converted to an unsigned byte. */
s32 get_encounter_cd_ready(void) {
    return (u8) encounter_cd_ready;
}
