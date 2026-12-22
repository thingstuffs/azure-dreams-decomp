#include "dungeon/player.h"
#include "common.h"
#include "shared/dungeon_status.h"

/* Set object state 0x15, clear two fields, and update the shared value and counter. */
void begin_player_trap_trigger(PlayerRecord *player, ObjectPosition *unused_1, SpriteFrameState *unused_2, ActorRecord *shared_value) {
    ActorRecord *actor = &player->actor;

    actor->action_id = 0x15;
    actor->action_phase = 0;
    actor->unk_8C.handler = 0;
    g_dungeon_status.active_actor = shared_value;
    g_dungeon_status.trap_counts.pending_trap_count++;
}
