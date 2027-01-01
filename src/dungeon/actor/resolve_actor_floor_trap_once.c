#include "common.h"
#include "shared/entity.h"
#include "dungeon/actor/state.h"
#include "dungeon/player/object.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level.h"

/* Springs the floor trap under an actor once it can claim the dungeon action. Returns 0 while the trap is not done. */
s32 resolve_actor_floor_trap_once(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                  ActorRecord *actor) {
    s32 raw_result;
    s16 result;

    if (body->action_phase == ACTOR_FLOOR_TRAP_SPRING) {
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
            return TRAP_RESULT_PENDING;
        }
        if (try_claim_dungeon_action_slot(actor) != 0) {
            return TRAP_RESULT_PENDING;
        }

        raw_result = trigger_actor_floor_trap(sprite, actor);
        result = raw_result;
        if (result != TRAP_RESULT_PENDING) {
            g_dungeon_status.active_actor = NULL;
            g_dungeon_status.trap_counts.pending_trap_count -= 1;
            body->action_phase = ACTOR_FLOOR_TRAP_DONE;
        }
    } else {
        raw_result = TRAP_RESULT_RESTORE_CONTROL;
    }
    result = raw_result;
    return result;
}
