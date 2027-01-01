#include "common.h"
#include "town/player/state.h"

/* Sets the collider's response side on each axis from the flags; the lower bit goes first. */
void set_collider_flags_from_hit_sides(s32 flags, TownObjectRecord *object) {
    if (flags & TOWN_HIT_MAX_X) {
        object->collider.response_flags[CONTACT_MAX_X] = 1;
    } else {
        if (flags & TOWN_HIT_MIN_X) {
            object->collider.response_flags[CONTACT_MIN_X] = 1;
        }
    }
    if (flags & TOWN_HIT_MAX_Y) {
        object->collider.response_flags[CONTACT_MAX_Y] = 1;
        return;
    }
    if (flags & TOWN_HIT_MIN_Y) {
        object->collider.response_flags[CONTACT_MIN_Y] = 1;
    }
}
