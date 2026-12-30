#include "dungeon/level/tile_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"

struct ObjectPosition;
#include "common.h"
#include "dungeon/actor/ability_eligibility.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/monster/golem.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "dungeon/player/object/action_state.h"
#include "shared/actor_action_flags.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"

/* Combat parameters for begin_golem_charged_punch. */
enum GolemPunchParameters {
    GOLEM_PUNCH_ATTACK_BONUS = 8, /* Add the charged punch bonus to the attack */
    GOLEM_PUNCH_RANGE_TILES = 8, /* Stop looking for a punch target after this many tiles */
    GOLEM_PUNCH_ACCURACY = 0x7E, /* Set the hit baseline before preparing damage for the charged punch */
};

/* Return values of begin_golem_charged_punch. */
enum GolemPunchResult {
    GOLEM_PUNCH_DEFERRED = -1, /* Defer the punch while the turn or the action slot is unavailable */
    GOLEM_PUNCH_STARTED = 0, /* Enter the charged punch state even if the scan found no target */
};

/* Scan up to eight open tiles ahead within 63 height units of Golem's floor. Start the punch with or without a
 * target. Return 0 on success and -1 if busy. */
s32 begin_golem_charged_punch(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    u32 dir_index;
    s32 step_count;
    s16 tile_x;
    s16 tile_y;
    s32 check_result;
    ActorRecord *target;
    s32 world_x;
    s32 next_world_x;
    s32 world_y;
    ObjectNodeHeader *actor_node;
    s16 next_height;
    u16 direction;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return GOLEM_PUNCH_DEFERRED;
    }
    if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING) && (g_dungeon_status.flags & TURN_PLAYER_STEP)) {
        return GOLEM_PUNCH_DEFERRED;
    }
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return GOLEM_PUNCH_DEFERRED;
    }
    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    check_result = try_claim_dungeon_action_slot(actor);
    step_count = 0;
    if (check_result != 0) {
        return GOLEM_PUNCH_DEFERRED;
    }

    dir_index = FACING_DIRECTION(actor->creature.facing);
    tile_x = sprite->tile_x;
    tile_y = sprite->tile_y;
    direction = dir_index;
    body->tail.scratch.golem.tile_x = tile_x;
    body->tail.scratch.golem.tile_y = tile_y;

    do {
        s32 next_tile_x;
        u32 next_tile_y;

        world_x = tile_origin(tile_x);
        world_y = tile_origin(tile_y);
        if (is_next_tile_blocked_or_without_floor(world_x, world_y,
                                                  actor->creature.ground_height, direction << DIRECTION_SHIFT) != 0) {
            break;
        }

        next_world_x = tile_center(tile_x + dir_step_x[dir_index]);
        next_height = sample_terrain_surface_height(next_world_x, tile_center(tile_y + dir_step_y[dir_index]),
                                                    actor->creature.ground_height - HEIGHT_STEP);
        if (next_height > TERRAIN_NO_FLOOR) {
            break;
        }
        if ((u16)(next_height - actor->creature.ground_height + 63) >= 127) {
            break;
        }

        next_tile_x = (u16)dir_step_x[dir_index];
        next_tile_y = (u16)dir_step_y[dir_index];
        next_tile_x = (u16)(tile_x + next_tile_x);
        next_tile_y = (u16)(tile_y + next_tile_y);
        target = find_eligible_entry_at_coordinates(actor, next_tile_x, next_tile_y);
        if (target != NULL) {
            body->tail.scratch.golem.charge_state = GOLEM_PUNCH_TARGET_LOCKED;
            body->tail.scratch.golem.punch_distance = step_count + 1;
            actor->creature.target = target;
            break;
        }

        step_count++;
        tile_x += dir_step_x[dir_index];
        tile_y += dir_step_y[dir_index];
        body->tail.scratch.golem.tile_y = tile_y;
        body->tail.scratch.golem.tile_x = tile_x;
    } while (step_count < GOLEM_PUNCH_RANGE_TILES);

    body->action_id = GOLEM_STATE_CHARGED_PUNCH;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    body->action_timer = 8;
    actor->creature.accuracy = GOLEM_PUNCH_ACCURACY;
    actor->creature.attack_bonus = GOLEM_PUNCH_ATTACK_BONUS;
    advance_status_timers(actor);
    actor->creature.pending_turn_updates--;
    actor_node = NODE_HEADER(actor);
    if (body->tail.scratch.golem.charge_state == GOLEM_PUNCH_TARGET_LOCKED) {
        prepare_directional_attack(actor, sprite, actor->creature.facing,
                                   (s16)(step_count + 1), actor->creature.target);
    } else {
        start_camera_tracking_if_near(actor_node, position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    }
    return GOLEM_PUNCH_STARTED;
}
