#include "common.h"
#include "shared/town_object.h"
#include "shared/object_index_slots.h"
#include "engine/node.h"
#include "town/person.h"
#include "town/person/object.h"

/* Take the object's node off the draw list, clear its motion ID and restore its normal setup. */
void unregister_and_update_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    unlink_node_if_registered(object);
    object_index_slots[object->slot].motion_id = 0;
    reset_person_animation_and_script_handler(object, position, sprite);
}
