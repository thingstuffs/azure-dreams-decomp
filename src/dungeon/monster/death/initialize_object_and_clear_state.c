
#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/death.h"

/* Advances Death's hop and shrink, saves the action height in saved_motion, and clears the height's whole units, the
 * velocity and the acceleration. */
void update_death_hop_and_shrink(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 saved_motion;

    update_actor_hop_and_shrink(body, position, sprite, actor);
    saved_motion = body->action_data.height;
    body->action_data.halves.high = 0;
    body->tail.scratch.death.velocity = 0;
    body->tail.scratch.death.acceleration = 0;
    body->tail.scratch.death.saved_motion = saved_motion;
}
