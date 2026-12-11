#include "common.h"
#include "town/player/state.h"

/* Set state bytes from flags, giving lower bits priority within each pair. */
void set_state_bytes_from_flags(s32 flags, TownObjectRecord *object) {
    if (flags & 1) {
        object->blocked_x_high = 1;
    } else {
        if (flags & 0x10) {
            object->blocked_x_low = 1;
        }
    }
    if (flags & 0x100) {
        object->blocked_y_high = 1;
        return;
    }
    if (flags & 0x1000) {
        object->blocked_y_low = 1;
    }
}
