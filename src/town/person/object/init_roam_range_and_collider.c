#include "common.h"
#include "town/person/current_transform_object_data.h"
#include "town/scene/list_setup.h"
#include "town/person/object.h"

#include "town/system/collision/collider_overlap_tests.h"
#include "town/scene.h"


/* Lets the person roam 0x40 units each way and registers its collider with the bounds of its state;
 * remove_selected_person_on_script takes over. */
void init_roam_range_and_collider(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused_sprite) {
    object->roam_range_x = 0x40;
    object->roam_range_y = 0x40;
    init_scene_node_mode_1(&object->collider.head, position, person_transform_defaults[(u8)object->state_index]);
    object->state_callback = remove_selected_person_on_script;
}
