#include "shared/dungeon_status.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/* Sets entity state ACTOR_STATE_FADE_OUT, resets progress, sets status flags, and increments the global counter. */
void begin_actor_fade_out(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                          ActorRecord *actor) {
    body->action_id = ACTOR_STATE_FADE_OUT;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    sprite->flags |= SPRITE_ANIM_PAUSED;
    body->action_timer = 0;
    g_dungeon_status.activity_counts.parts.pending_action_count++;
    actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
}
