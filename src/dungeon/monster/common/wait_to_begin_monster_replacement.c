#include "shared/entity.h"
#include "common.h"
#include "dungeon/monster/kid.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/block.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/object/action_state.h"

/* Puts the monster into the replacement state with no turns left; once the choosing is over and no dungeon activity
 * is pending, clears its handler and counts a pending action. */
void wait_to_begin_monster_replacement(ActorRecord *body, ObjectPosition *unused_position,
                                       SpriteFrameState *unused_sprite, ActorRecord *actor) {
    s32 replacement_action = MONSTER_STATE_REPLACEMENT;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    body->action_callback.handler = wait_to_begin_monster_replacement;
    body->action_id = replacement_action;
    body->action_phase = ACTOR_REPLACE_DELAY;
    actor->creature.pending_turn_updates = 0;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        body->action_callback.handler = NULL;
        body->action_id = replacement_action;
        body->action_phase = ACTOR_REPLACE_DELAY;
        entity_load_phase = ENTITY_LOAD_BEGIN;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}
