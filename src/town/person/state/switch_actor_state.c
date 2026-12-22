#include "common.h"
#include "shared/town_object.h"
#include "town/person/state.h"
#include "town/person.h"

#include "town/person/object/initialize_object_entries_api.h"


/* Switch the actor state and callback when the countdown expires, then reset it to five ticks. */
void switch_actor_state(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    actor->timer--;
    if ((s16)actor->timer <= 0) {
        initialize_object_entries(actor, sprite, actor_state_switch_heading_entries);
        actor->handler = &apply_setup_on_timeout_variant_2;
        actor->timer = 5;
    }
}
