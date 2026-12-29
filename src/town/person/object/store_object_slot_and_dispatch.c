#include "common.h"
#include "shared/object_node.h"
#include "shared/object_index_slots.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"

/* Store the person's node and clear the slot's motion ID. Restore the descriptor's animations, install the script
 * motion handler and clear the active flag. */
void store_person_in_slot_and_reset(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object_index_slots[object->slot].node = NODE_HEADER(object);
    object_index_slots[object->slot].motion_id = 0;
    reset_person_animation_and_script_handler(object, position, sprite);
}
