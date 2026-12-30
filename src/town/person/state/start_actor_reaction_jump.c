#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "town/person/state.h"
#include "town/person/object.h"
#include "town/data.h"
#include "town/person/motion.h"

/* Start the reaction animations and launch the actor upward at 10 units per tick under update_reaction_rise. */

void start_actor_reaction_jump(TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    set_direction_animations(actor, sprite, person_reaction_object_entries);
    actor->state_callback = update_reaction_rise;
    position->velocity_z.v = -10 * 0x10000;
}
