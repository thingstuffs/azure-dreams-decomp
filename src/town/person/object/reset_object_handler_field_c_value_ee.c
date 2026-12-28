/* Reset object handler field 6c value 15 46ee4. */
#include "common.h"
#include "shared/object_index_slots.h"


#include "town/person/object/object_entries_aliases.h"
#include "town/person/object.h"
#include "town/person/motion.h"


/*
 * Reinitializes entries from the descriptor, clears the indexed motion ID and installs
 * start_jump_after_delay with count 0x15.
 */
void start_person_jump_countdown(TownObjectRecord *object, struct ObjectPosition *unused_position, SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, object->descriptor->entries[7]);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = start_jump_after_delay;
    object->timer = 0x15;
}
