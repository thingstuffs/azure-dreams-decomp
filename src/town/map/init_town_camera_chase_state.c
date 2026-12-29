#include "town/map/camera.h"
#include "shared/entity_objects.h"
#include "town/map.h"
#include "town/map/object.h"
#include "town/map/state.h"

/* Start the town chase camera at the player's view position, with no override and midpoint tracking reset. The target
 * selection starts once is_runtime_script_or_map_change_pending allows it. */
void init_town_camera_chase_state(TownCameraState *control) {
    ObjectPosition *dst = &town_position_reference_state;
    s32 reference_y;

    town_position_reference_state.x.v = view_reference_entity.x.v;
    reference_y = view_reference_entity.y.v;
    dst->z.v = view_reference_entity.z.v;
    dst->y.v = reference_y;
    control->select_target = enable_camera_target_selection;
    control->override_target = 0;
    initialize_midpoint_tracking(control);
}
