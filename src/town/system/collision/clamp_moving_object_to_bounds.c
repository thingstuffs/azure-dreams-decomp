#include "common.h"
#include "shared/entity.h"

#include "shared/entity.h"
#include "town/player/state.h"
#include "town/player/state_fields.h"

/* Applies the map bounds when the object moves in X or Y and returns their flags, else 0. */
s32 clamp_moving_object_to_bounds(ObjectPosition *motion) {
    if (motion->velocity_x.v != 0 || motion->velocity_y.v != 0) {
        return clamp_xy_and_stop_blocked_motion(motion);
    }
    return TOWN_HIT_NONE;
}
