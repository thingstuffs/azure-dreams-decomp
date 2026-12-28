#include "common.h"
#include "shared/entity.h"

#include "shared/entity.h"
#include "town/player/state_fields.h"


/* Process the state when either trailing field is nonzero, otherwise return zero. */
s32 clamp_moving_object_to_bounds(ObjectPosition *motion) {
    if (motion->velocity_x.v != 0 || motion->velocity_y.v != 0) {
        return clamp_xy_and_stop_blocked_motion(motion);
    }
    return 0;
}
