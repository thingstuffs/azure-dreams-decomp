#include "town/map/camera.h"
#include "town/map/state.h"
#include "town/map.h"



/* Install midpoint tracking and initialize its targets and position. */
void initialize_midpoint_tracking(TownCameraState *state) {
    state->track_target = track_camera_midpoint;
    state->target = &town_position_reference_state;
    state->previous_target = &town_position_reference_state;
    state->other = &town_position_reference_state;
    state->position.x = town_position_reference_state.x.v;
    state->position.y = state->other->y.v;
    state->position.z = state->other->z.v;
    set_view_triplet_source(&state->position);
}
