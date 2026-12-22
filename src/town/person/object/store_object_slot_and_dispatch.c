#include "common.h"
#include "shared/object_node.h"
#include "shared/object_index_slots.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"

/* Store the object in its slot, mark the slot inactive, and call the next handler. */
void store_object_slot_and_dispatch(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object_index_slots[object->slot].object = NODE_HEADER(object);
    object_index_slots[object->slot].motion_id = 0;
    apply_object_setup_and_update(object, position, sprite);
}
