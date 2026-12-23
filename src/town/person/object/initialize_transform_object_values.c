#include "common.h"
#include "town/person/current_transform_object_data.h"
#include "town/scene/list_setup.h"
#include "town/person/object.h"

#include "town/scene/active_object_overlap_g00529.h"
#include "town/scene.h"


/* Initialize the object values to 0x40, apply its indexed setup, and install its checked transform callback. */
void initialize_transform_object_values(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused_sprite) {
    object->roam_range_x = 0x40;
    object->roam_range_y = 0x40;
    init_scene_node_mode_1(&object->collider.head, position, person_transform_defaults[(u8)object->state_index]);
    object->state_callback = process_checked_transform_object;
}
