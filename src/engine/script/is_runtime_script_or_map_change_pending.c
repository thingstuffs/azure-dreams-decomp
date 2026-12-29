#include "engine/message/data.h"
#include "engine/object.h"
#include "engine/script.h"

/* Report an active runtime script or, outside the dungeon, a pending map change. */
s32 is_runtime_script_or_map_change_pending(void) {
    return is_script_or_map_change_pending(&runtime_script_state);
}
