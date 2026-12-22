
#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/death.h"

/* Initialize the object, save its A4 value, and clear its trailing state. */
void initialize_object_and_clear_state(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 saved_motion;

    update_actor_hop_and_shrink(body, position, sprite, actor);
    saved_motion = body->action_data.height;
    body->action_data.halves.high = 0;
    body->tail.scratch.death.velocity = 0;
    body->tail.scratch.death.acceleration = 0;
    body->tail.scratch.death.saved_motion = saved_motion;
}
