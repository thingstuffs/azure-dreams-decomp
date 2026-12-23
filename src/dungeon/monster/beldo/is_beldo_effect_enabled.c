#include "common.h"
#include "shared/sys_flags.h"
#include "dungeon/monster/beldo.h"
#include "shared/action_log_codes.h"


/* Returns whether system_update_flags has bit 0x10 set. */
s32 is_beldo_effect_enabled(void) {
    if (system_update_flags & LOG_SCRIPT_ENDED) {
        return 1;
    }
    return 0;
}
