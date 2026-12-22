#include "shared/dungeon_status.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"


/* Sets entity state ACTOR_STATE_FADE_OUT, resets progress, sets status flags, and increments the global counter. */
void begin_actor_flagged_action(ActorRecord *entity, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *stats_actor) {
    entity->action_id = ACTOR_STATE_FADE_OUT;
    entity->action_phase = 0;
    entity->action_callback.handler = 0;
    sprite->flags |= SPRITE_ANIM_PAUSED;
    entity->action_timer = 0;
    g_dungeon_status.activity_counts.parts.pending_action_count++;
    stats_actor->flags1C |= ACTOR_NO_STATUS_TINT;
}
