#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "town/person/object_slots.h"

#include "town/person/object_setup.h"
#include "town/person.h"
#include "town/person/object.h"
/* Install the actor's response tables and process input when either masked flag is set. */
void install_actor_response_tables(TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    if (sprite->flags & SPRITE_ANIM_DONE) {
        actor->state_handlers = town_actor_response_state_handlers;
        actor->indexed_handlers = town_actor_response_indexed_handlers;
        actor->animation_tables.as_pv = town_actor_response_animation_tables;
        actor->descriptor = &town_actor_response_descriptor;
        apply_object_setup_and_update(actor, position, sprite);
    }
}
