#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/monster/baloon.h"
#include "dungeon/player/object.h"

/* Clears the object's high flag bit and conditionally resets state and decrements its counter. */
void wait_for_baloon_activity(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor) {
    actor->movement_queue_state &= 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) && (try_claim_dungeon_action_slot(actor) == 0)
        && (try_claim_dungeon_action_slot(actor) == 0)) {
        body->action_callback.handler = 0;
        body->action_id = BALOON_STATE_TELEPORT;
        body->action_phase = 0;
        body->action_timer = 0;
        advance_status_timers(actor);
        actor->pending_turn_updates--;
    }
}
