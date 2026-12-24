#include "common.h"
#include "shared/sys_flags.h"
#include "dungeon/monster/beldo.h"
#include "shared/action_log_codes.h"


/* Returns whether system_update_flags has bit 0x10 set. */
s32 has_scene_script_ended(void) {
    if (system_update_flags & LOG_SCRIPT_ENDED) {
        return 1;
    }
    return 0;
}
