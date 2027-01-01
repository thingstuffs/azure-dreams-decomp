#include "common.h"
#include "shared/object_index_slots.h"
#include "engine/node.h"
#include "town/person/object.h"
#include "town/scene/object.h"

#include "town/system/collision/unlink_scene_list_node.h"
#include "town/person/object_setup.h"
#include "town/scene/list_setup.h"

/* Clear the motion ID, apply the normal setup, then take the person out of the scene and mark it for removal. */
void update_then_remove_town_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object_index_slots[object->slot].motion_id = 0;
    reset_person_animation_and_script_handler(object, position, sprite);
    unlink_scene_list_node(&object->collider.head);
    unlink_node_if_registered(object);
    clear_object_slot_and_mark_removed(object);
}
