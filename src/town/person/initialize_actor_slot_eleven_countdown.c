#include "common.h"
#include "town/person.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"

#include "town/data.h"


/* Initializes entries from timed_reaction_entries, clears D_800826B8, and installs lower_reaction_output_until_expiry with count four. */
void initialize_actor_slot_eleven_countdown(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    initialize_object_entries(actor, sprite, timed_reaction_entries);
    D_800826B8 = 0;
    actor->handler = lower_reaction_output_until_expiry;
    actor->timer = 4;
}
