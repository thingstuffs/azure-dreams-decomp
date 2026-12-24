#include "common.h"
#include "town/system/object_hooks.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"


#include "town/person/object/initialize_object_entries_api.h"
#include "town/person.h"
#include "shared/object_node.h"
#include "town/system.h"


/* Initialize the actor state, clear its entry flag, and set a callback with a 32-tick countdown. */
void initialize_actor_countdown_callback(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    initialize_object_entries(actor, sprite, countdown_object_heading_entries);
    object_index_slots[actor->slot].motion_id = 0;
    actor->handler = &run_setup_on_timer_expiry;
    actor->timer = 0x20;
}
