#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/graphics.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "dungeon/monster/saber.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/player/object.h"

#include "shared/gpu_packets.h"
#include "dungeon/effect/camera_follow.h"

/* Starts Saber's strike at the tile ahead, which also breaks walls and rocks. The banks of Glacier and Snowman hold
 * copies, where the same state number is their own special action. */
void begin_monster_special_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                  ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = MONSTER_STATE_SPECIAL_ACTION;
            body->action_callback.handler = NULL;
            body->action_phase = ACTOR_BREAK_OBSTACLES_BEGIN;
            SELECT_VIEW_FRAMES(sprite, saber_break_obstacles_direction_frames, actor->creature.facing);
            advance_status_timers(actor);
            actor->creature.pending_turn_updates--;
        }
    }
}
