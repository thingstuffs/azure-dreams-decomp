/* Transform state. */
#include "slus/map_state.h"
#include "town/person/transform_state_g00657.h"
#include "town/person.h"
#include "town/scene.h"
#include "shared/direction.h"

/* Returns the address of the indexed 24-byte entry. */
CollisionBounds *get_transform_entry_by_index(s32 entry_index) {
    return &transform_collision_bounds[entry_index];
}

/* Sets the motion page and updates the object state and orientation. */
void update_transform_motion_page(TownObjectRecord *object_data, ObjectPosition *motion) {
    if (map_runtime_state.scene_selector == SCENE_PLACE && map_runtime_state.map_index == 23) {
        motion->z.v = WORLD_UNITS(-160);
    } else {
        motion->z.v = WORLD_UNITS(-32);
    }
    init_scene_node_mode_1(&object_data->collider.head, motion, get_transform_entry_by_index(0));
    object_data->state_callback = update_transform_state_value;
    object_data->collider.head.angle = (object_data->heading - ANGLE_HALF_TURN) & ANGLE_MASK;
}

/* Update the object's state value according to whether the pair check returns zero. */
void update_transform_state_value(TownObjectRecord *object) {
    CollisionBounds *bounds;
    s32 result;

    result = is_angle_within_tolerance(transform_reference_angle, object->collider.head.angle);
    if (result != 0) {
        bounds = get_transform_entry_by_index(0);
    } else {
        bounds = get_transform_entry_by_index(1);
    }
    object->collider.head.bounds = bounds;
}
