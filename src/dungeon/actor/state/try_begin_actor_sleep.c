#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/state.h"
#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/* Defer sleep during action selection or a player step, then reject it if paralysed. Otherwise start sleep, using
 * facing frames if supplied. */
s32 try_begin_actor_sleep(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite,
                          u8 *direction_frames) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
        actor->action_id = ACTOR_STATE_NO_OP;
        return 1;
    }
    if (actor->creature.state_flags & ACTOR_PARALYZED) {
        actor->action_id = ACTOR_STATE_NO_OP;
        actor->creature.state_flags &= ~ACTOR_ASLEEP;
        return 0;
    }

    actor->action_id = ACTOR_STATE_ASLEEP;
    actor->action_phase = ACTOR_REST_BEGIN;
    actor->action_callback.handler = NULL;
    if (direction_frames != NULL) {
        SELECT_VIEW_FRAMES(sprite, direction_frames, actor->creature.facing);
    }
    g_dungeon_status.activity_counts.parts.pending_action_count++;
    actor->creature.state_flags &= ~ACTOR_HOVERING;
    return 1;
}
