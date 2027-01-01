#include "dungeon/player.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/state_ids.h"

/* Start the floor trap at phase zero with no callback, set the active actor and increment the pending trap count. */
void begin_player_trap_trigger(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                               ActorRecord *active_actor) {
    ActorRecord *actor = &player->actor;

    actor->action_id = ACTOR_STATE_FLOOR_TRAP;
    actor->action_phase = ACTOR_FLOOR_TRAP_SPRING;
    actor->action_callback.handler = NULL;
    g_dungeon_status.active_actor = active_actor;
    g_dungeon_status.trap_counts.pending_trap_count++;
}
