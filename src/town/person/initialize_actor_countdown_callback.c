#include "common.h"
#include "town/system/object_hooks.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"


#include "town/person/object/initialize_object_entries_api.h"
#include "town/person.h"
#include "shared/object_node.h"
#include "town/system.h"


/* Load the countdown animations, clear the motion ID and wait 32 ticks before applying the person's normal setup. */
void initialize_actor_countdown_callback(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    set_direction_animations(actor, sprite, countdown_object_heading_entries);
    object_index_slots[actor->slot].motion_id = 0;
    actor->handler = &run_setup_on_timer_expiry;
    actor->timer = 0x20;
}
