#include "common.h"
#include "dungeon/actor/motion.h"
#include "shared/dungeon_status.h"

#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/actor/status.h"



#include "dungeon/actor/spend_actor_mp_api.h"
/* Walks the actor to its tile. On arrival the step costs MP, the status timers advance and the tile is checked for a hidden trap; unless one goes off,
 * the walk ends with the height back at 0. Fast turns also clear the whole part of the height. */
void walk_actor_to_tile_and_reset_height(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, motion, sprite, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) <= 0) {
            return;
        }
        body->action_callback.handler = &update_actor_facing_animation;
        body->height_offset.value = 0;
    }
    if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = 0;
    }
}
