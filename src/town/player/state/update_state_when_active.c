#include "common.h"
#include "shared/entity.h"

#include "shared/entity.h"
#include "town/player/state_fields.h"


/* Process the state when either trailing field is nonzero, otherwise return zero. */
s32 update_state_when_active(ObjectPosition *motion) {
    if (motion->velocity_x.v != 0 || motion->velocity_y.v != 0) {
        return update_object_and_clear_status_fields(motion);
    }
    return 0;
}
