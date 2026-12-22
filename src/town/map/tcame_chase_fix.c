#include "town/map/camera.h"
#include "town/map.h"

/* Use the supplied position as the camera target override. */
void tcame_chase_fix(ObjectPosition *target_position) {
    town_camera_chase_state.override_target = target_position;
}
