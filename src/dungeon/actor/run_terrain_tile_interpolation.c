#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"

/* Runs terrain-tile interpolation and installs update_actor_facing_animation when it completes. */
void run_terrain_tile_interpolation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, motion, sprite, actor) != 0) {
        body->action_callback.handler = update_actor_facing_animation;
    }
}
