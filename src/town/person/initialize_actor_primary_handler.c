#include "common.h"
#include "town/person.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "town/person/state_updates.h"
#include "town/person/action_heading_tables.h"

/* Initializes entries from primary_reaction_entries and installs advance_nico_reaction as the actor handler. */
void start_nico_leaving_screen(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    set_direction_animations(actor, sprite, primary_reaction_entries);
    actor->handler = advance_nico_reaction;
}
