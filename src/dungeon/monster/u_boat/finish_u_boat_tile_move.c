#include "common.h"
#include "shared/entity.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"





#include "dungeon/monster/u_boat.h"
#include "dungeon/spell/casting_and_effect_loading.h"

/* On arrival, pay the normal step cost if surfaced or a base 1/16 MP if submerged. Advance statuses and resume
 * unless a surfaced U-Boat triggers a trap. */
void finish_u_boat_tile_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor_arg)
{
    SpriteFrameState *sprite_alias = sprite;
    void *actor = actor_arg;

    if (update_actor_movement_to_tile(body, motion, sprite_alias, actor_arg) != 0) {
        if (body->tail.scratch.u_boat.submerged == U_BOAT_SURFACED) {
            spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
            advance_status_timers(actor);
            if (check_actor_floor_trap(sprite_alias, actor) <= 0) {
                return;
            }
        } else {
            spend_actor_mp(actor, 0x10);
            advance_status_timers(actor);
        }
        body->action_callback.handler = update_actor_turn_and_action;
    }

    if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = HOVER_HEIGHT;
        if (body->tail.scratch.u_boat.submerged != U_BOAT_SURFACED) {
            body->height_offset.parts.high = 0;
        }
    }
}
