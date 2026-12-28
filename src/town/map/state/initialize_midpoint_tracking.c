#include "town/map/camera.h"
#include "town/map/state.h"
#include "town/map.h"



/* Install midpoint tracking and initialize its targets and position. */
void initialize_midpoint_tracking(TownCameraState *camera) {
    camera->track_target = track_camera_midpoint;
    camera->target = &town_position_reference_state;
    camera->previous_target = &town_position_reference_state;
    camera->midpoint_partner = &town_position_reference_state;
    camera->position.x = town_position_reference_state.x.v;
    camera->position.y = camera->midpoint_partner->y.v;
    camera->position.z = camera->midpoint_partner->z.v;
    set_view_triplet_source(&camera->position);
}
