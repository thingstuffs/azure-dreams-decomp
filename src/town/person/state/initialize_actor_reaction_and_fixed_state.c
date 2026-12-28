#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "town/person/state.h"
#include "town/person/object.h"
#include "town/data.h"
#include "town/person/motion.h"

/* Pointer arguments follow the matched set_direction_animations body. */


void start_actor_reaction_jump(TownObjectRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite) {
    set_direction_animations(actor, sprite, person_reaction_object_entries);
    actor->state_callback = advance_reaction_rise;
    motion->velocity_z.v = -10 * 0x10000;
}
