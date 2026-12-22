#include "town/map/camera.h"
#include "town/map/state.h"
#include "town/map.h"



/* Install midpoint tracking and initialize its targets and position. */
void initialize_midpoint_tracking(TownCameraState *camera) {
    camera->track_target = track_camera_midpoint;
    camera->target = &town_position_reference_state;
    camera->previous_target = &town_position_reference_state;
    camera->other = &town_position_reference_state;
    camera->position.x = town_position_reference_state.x.v;
    camera->position.y = camera->other->y.v;
    camera->position.z = camera->other->z.v;
    set_view_triplet_source(&camera->position);
}
