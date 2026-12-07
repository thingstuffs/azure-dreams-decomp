#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"

/* Runs terrain-tile interpolation and installs update_actor_facing_animation when it completes. */
void run_terrain_tile_interpolation(ActorRecord *owner, ObjectPosition *motion, SpriteFrameState *tile, ActorRecord *height) {
    if (interpolate_actor_to_terrain_tile(owner, motion, tile, height) != 0) {
        owner->unk_8C.handler = update_actor_facing_animation;
    }
}
