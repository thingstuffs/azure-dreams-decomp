#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person.h"
#include "town/person/motion.h"


/* Initialize the actor state, clear its entry flag, and start a 16-tick callback countdown. */
void start_halfway_motion(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    initialize_object_entries(actor, sprite, halfway_motion_heading_entries);
    object_index_slots[actor->slot].motion_id = 0;
    actor->timer = 0x10;
    actor->handler = move_motion_value_halfway_toward;
}
