#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "town/person/state.h"
#include "town/person/object.h"
#include "town/data.h"
#include "town/player/state.h"

/* Pointer arguments follow the matched initialize_object_entries body. */


void initialize_actor_reaction_and_fixed_state(TownObjectRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite) {
    initialize_object_entries(actor, sprite, person_reaction_object_entries);
    actor->state_callback = advance_player_state;
    motion->velocity_z.v = -10 * 0x10000;
}
