#include "common.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/player/state_fields.h"

extern void update_state_limits(ObjectPosition *position);

/* Update the object and clear fields selected by the combined status flags. */
s32 update_object_and_clear_status_fields(ObjectPosition *position) {
    s32 status_flags;

    update_state_limits(position);
    status_flags = clamp_coordinates_to_bounds(&position->x.v, &position->y.v);
    status_flags |= push_point_to_containing_edges(&position->x.v, &position->y.v);
    if (status_flags & 0x11) {
        position->velocity_x.v = 0;
    }
    if (status_flags & 0x1100) {
        position->velocity_y.v = 0;
    }
    return status_flags;
}
