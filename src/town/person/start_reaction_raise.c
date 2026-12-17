/* Configure this callback using its own slot, table addresses and state constants. */
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/person/object.h"
#include "town/person_callbacks_api.h"
#include "town/person/action_heading_tables.h"

#include "town/data.h"


/* Initializes entries from primary_reaction_entries, clears the reaction flag and installs raise_reaction_output_until_expiry with count eight. */
void start_reaction_raise(TownObjectRecord *actor, struct ObjectPosition *unused_position, SpriteFrameState *output) {
    initialize_object_entries(actor, output, primary_reaction_entries);
    D_800826B8 = 0;
    actor->handler = raise_reaction_output_until_expiry;
    actor->timer = 0x8;
}
