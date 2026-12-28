#include "common.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/player/state_fields.h"
#include "town/player/state.h"


/* Keep the position within limits, bounds and edges, zero the X or Y velocity on a side that was hit and return the
 * hit flags. */
s32 clamp_xy_and_stop_blocked_motion(ObjectPosition *position) {
    s32 status_flags;

    adjust_blocking_rect_x_edges_by_y(position);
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
