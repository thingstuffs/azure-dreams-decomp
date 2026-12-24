#include "common.h"
#include "dungeon/actor/motion.h"
#include "shared/dungeon_status.h"

#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/actor/status.h"



#include "dungeon/actor/spend_actor_mp_api.h"
                /* Updates the target and resets state after a successful check or a reset flag. */
void update_actor_target_after_check(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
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
