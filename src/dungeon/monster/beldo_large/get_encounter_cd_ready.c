#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/globals.h"


/* Returns whether the read of the encounter has ended. */
s32 get_encounter_cd_ready(void) {
    return encounter_cd_ready;
}
