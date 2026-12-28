#include "common.h"
#include "shared/entity.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/beldo.h"

#include "dungeon/actor/spend_actor_mp_api.h"

/* Moves Beldo to its tile; on arrival advances status timers and, unless a floor trap goes off, returns to its turn
 * routine. Fast turns keep it at hover height. */
void finish_beldo_tile_move(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    if (update_actor_movement_to_tile(entity, motion, sprite, actor) != 0) {
        spend_actor_mp(actor, 0);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) <= 0) {
            return;
        }
        entity->action_callback.handler = update_beldo_turn_action;
    }
    if (g_dungeon_status.flags & TURN_FAST) {
        entity->height_offset.parts.high = HOVER_HEIGHT;
    }
}
