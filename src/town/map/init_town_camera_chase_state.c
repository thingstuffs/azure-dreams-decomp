#include "town/map/camera.h"
#include "shared/entity_objects.h"
#include "town/map.h"
#include "town/map/object.h"
#include "town/map/state.h"

/* Copy the default position and initialize the primary camera callbacks. */
void init_town_camera_chase_state(TownCameraState *control) {
    ObjectPosition *dst = &town_position_reference_state;
    s32 value;

    town_position_reference_state.x.v = view_reference_entity.x.v;
    value = view_reference_entity.y.v;
    dst->z.v = view_reference_entity.z.v;
    dst->y.v = value;
    control->select_target = enable_camera_target_selection;
    control->override_target = 0;
    initialize_midpoint_tracking(control);
}
