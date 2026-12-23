#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/monster/baloon.h"
#include "dungeon/player/object.h"

/* Clears the object's high flag bit and conditionally resets state and decrements its counter. */
void wait_for_baloon_activity(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor) {
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)
        && (try_claim_dungeon_action_slot(actor) == 0)) {
        body->action_callback.handler = 0;
        body->action_id = BALOON_STATE_TELEPORT;
        body->action_phase = 0;
        body->action_timer = 0;
        advance_status_timers(actor);
        actor->pending_turn_updates--;
    }
}
