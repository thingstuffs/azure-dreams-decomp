#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/ghosh.h"
#include "shared/actor_action_flags.h"

/* Restore Ghosh's action and facing handler, decrement the pending action count and clear the actor's pending action
 * bit. */
void finish_ghosh_pending_action(ActorRecord *body, ObjectPosition *unused_position,
                                            SpriteFrameState *unused_sprite, ActorRecord *actor) {
    body->action_callback.handler = update_main_actor_action_and_facing;
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
}
