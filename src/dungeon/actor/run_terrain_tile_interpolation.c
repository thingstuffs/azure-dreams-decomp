#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"

/* Moves Frog to the middle of a free tile; when it is there, update_frog_turn takes over. Two further places of
 * this source do the same with the random warp and with the fade in. */
void settle_frog_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, position, sprite, actor) != 0) {
        body->action_callback.handler = update_frog_turn;
    }
}
