#include "dungeon/player.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/state_ids.h"

/* Set object state ACTOR_STATE_FLOOR_TRAP, clear two fields, and update the shared value and counter. */
void begin_player_trap_trigger(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *shared_value) {
    ActorRecord *actor = &player->actor;

    actor->action_id = ACTOR_STATE_FLOOR_TRAP;
    actor->action_phase = 0;
    actor->action_callback.handler = 0;
    g_dungeon_status.active_actor = shared_value;
    g_dungeon_status.trap_counts.pending_trap_count++;
}
