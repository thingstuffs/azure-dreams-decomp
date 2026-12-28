#include "common.h"
#include "shared/sys_flags.h"
#include "dungeon/monster/beldo.h"
#include "shared/action_log_codes.h"


s32 has_scene_script_ended(void) {
    if (system_update_flags & LOG_SCRIPT_ENDED) {
        return 1;
    }
    return 0;
}
