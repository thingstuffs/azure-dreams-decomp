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

/* Start Baloon's carry-up action: stop it, turn gravity off, save the ground height for later and use one of its
 * pending turns. */
void begin_baloon_carry_up(ActorRecord *body, ObjectPosition *position, SpriteFrameState *unused_sprite,
                           ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_callback.handler = NULL;
            body->action_id = BALOON_STATE_CARRY_UP;
            body->action_phase = 0;
            body->action_timer = 0;
            position->velocity_z.v = 0;
            position->velocity_y.v = 0;
            position->velocity_x.v = 0;
            body->height_offset.parts.high += actor->creature.ground_height;
            body->tail.scratch.baloon.saved_ground_height = actor->creature.ground_height;
            actor->creature.ground_height = 0;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            advance_status_timers(actor);
            actor->creature.pending_turn_updates--;
        }
    }
}
