#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/monster/baloon.h"
#include "dungeon/player/object.h"

/* Ends the path choice and, outside the choosing pass and with the action slot, starts Baloon teleporting and uses up
 * one of its turns. */
void begin_baloon_teleport(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                           ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0) &&
        (try_claim_dungeon_action_slot(actor) == 0)) {
        body->action_callback.handler = NULL;
        body->action_id = BALOON_STATE_TELEPORT;
        body->action_phase = 0;
        body->action_timer = 0;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
    }
}
