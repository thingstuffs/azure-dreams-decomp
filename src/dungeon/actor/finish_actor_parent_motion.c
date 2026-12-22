#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"

/*
 * Resumes actor action handling after the parent transform update succeeds and the floor-trap
 * check returns positive.
 */
void finish_actor_parent_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_transform_from_parent(body, position, sprite, actor) && (s16) check_actor_floor_trap(sprite, actor) > 0) {
        body->action_callback.handler = update_actor_facing_animation;
    }
}
