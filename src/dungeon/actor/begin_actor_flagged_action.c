#include "shared/dungeon_status.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"


/* Sets entity state 0x14, resets progress, sets status flags, and increments the global counter. */
void begin_actor_flagged_action(ActorRecord *entity, ObjectPosition *unused, SpriteFrameState *status, ActorRecord *stats_actor) {
    entity->action_id = 0x14;
    entity->action_phase = 0;
    entity->unk_8C.handler = 0;
    status->flags = (u16)(status->flags | SPRITE_ANIM_PAUSED);
    entity->action_timer = 0;
    g_dungeon_status.activity_counts.parts.pending_action_count = g_dungeon_status.activity_counts.parts.pending_action_count + 1;
    stats_actor->flags1C = (s32)(stats_actor->flags1C | 0x10000000);
}
