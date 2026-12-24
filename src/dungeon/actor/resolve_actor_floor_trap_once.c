#include "common.h"
#include "shared/entity.h"
#include "dungeon/actor/state.h"
#include "dungeon/player/object.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state_ids.h"

/* Attempts a pending action and updates dungeon state on success. */
s32 resolve_actor_floor_trap_once(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 result;

    if (body->action_phase == ACTOR_FLOOR_TRAP_SPRING) {
        actor->movement_queue_state &= PATH_LENGTH_MASK;
        if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
            return 0;
        }
        if (try_claim_dungeon_action_slot(actor) != 0) {
            return 0;
        }

        result = trigger_actor_floor_trap(sprite, actor);
        if ((s16)result != 0) {
            g_dungeon_status.active_actor = 0;
            g_dungeon_status.trap_counts.pending_trap_count -= 1;
            body->action_phase = ACTOR_FLOOR_TRAP_DONE;
        }
    } else {
        result = 1;
    }
    return (s16)result;
}
