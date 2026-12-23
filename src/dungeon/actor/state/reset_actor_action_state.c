#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/state.h"
#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"


/* Resets actor action state and selects a sprite frame for its facing direction. */
s32 reset_actor_action_state(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite, u8 *direction_frames)
{
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
        actor->action_id = ACTOR_STATE_NO_OP;
        return 1;
    }
    if (actor->flags1C & ACTOR_PARALYZED) {
        actor->action_id = ACTOR_STATE_NO_OP;
        actor->flags1C &= ~ACTOR_ASLEEP;
        return 0;
    }

    actor->action_id = ACTOR_STATE_ASLEEP;
    actor->action_phase = 0;
    actor->action_callback.handler = 0;
    if (direction_frames != 0) {
        sprite->frameTable = direction_frames;
        select_sprite_entry(sprite,
            direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
    }
    g_dungeon_status.activity_counts.parts.pending_action_count++;
    actor->flags1C &= ~ACTOR_HOVERING;
    return 1;
}
