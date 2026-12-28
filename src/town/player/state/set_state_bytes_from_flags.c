#include "common.h"
#include "town/player/state.h"

/* Set state bytes from flags, giving lower bits priority within each pair. */
void set_collider_flags_from_hit_sides(s32 flags, TownObjectRecord *object) {
    if (flags & 1) {
        object->collider.response_flags[3] = 1;
    } else {
        if (flags & 0x10) {
            object->collider.response_flags[2] = 1;
        }
    }
    if (flags & 0x100) {
        object->collider.response_flags[5] = 1;
        return;
    }
    if (flags & 0x1000) {
        object->collider.response_flags[4] = 1;
    }
}
