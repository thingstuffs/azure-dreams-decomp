#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "dungeon/monster/baloon.h"
#include "dungeon/player/object.h"
#include "dungeon/effect/camera_follow.h"

/* Reset motion and transfer the pending amount after the entity checks pass. */
void begin_baloon_fall(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *unused_sprite, ActorRecord *actor) {
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), motion, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_callback.handler = 0;
            body->action_id = BALOON_STATE_CARRY_UP;
            body->action_phase = 0;
            body->action_timer = 0;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            body->height_offset.parts.high = body->height_offset.parts.high + actor->ground_height;
            body->tail.scratch.baloon.saved_ground_height = actor->ground_height;
            actor->ground_height = 0;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            advance_status_timers(actor);
            actor->pending_turn_updates--;
        }
    }
}
