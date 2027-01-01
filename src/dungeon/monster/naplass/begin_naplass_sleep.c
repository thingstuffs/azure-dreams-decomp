#include "engine/graphics.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/monster/naplass.h"
#include "shared/gpu_packets.h"
#include "dungeon/actor/state_ids.h"

/* Outside turn selection, once no activity is pending, Naplass requests four turns of sleep.
 * This turn counts immediately and Naplass can wake early. */
void begin_naplass_sleep(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                         ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        body->action_id = ACTOR_STATE_ASLEEP;
        body->action_callback.handler = NULL;
        body->action_phase = ACTOR_REST_BEGIN;
        SELECT_VIEW_FRAMES(sprite, naplass_sleep_start_direction_frames, actor->creature.facing);
        actor->creature.state_flags |= ACTOR_ASLEEP;
        set_or_clear_actor_status_slot(actor, STATUS_SLEEP, 4);
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}
