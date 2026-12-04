/* Reset object handler field 6c value 15 46ee4. */
#include "common.h"
#include "shared/object_index_slots.h"


#include "town/person/object/object_entries_aliases.h"
#include "town/person/object.h"
#include "town/person/motion.h"


/*
 * Reinitializes entries from the descriptor, clears the indexed motion ID and installs
 * expire_motion_timer with count 0x15.
 */
void start_person_jump_countdown(TownObjectRecord *object, struct ObjectPosition *unused_position, SpriteFrameState *updateValue) {
    PersonDescriptor *descriptor;

    descriptor = object->descriptor;
    initialize_object_entries(object, updateValue, descriptor->entries[7]);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = expire_motion_timer;
    object->timer = 0x15;
}
