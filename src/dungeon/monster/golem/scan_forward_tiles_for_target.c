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


/* Looks up to eight tiles ahead for a target, as far as the floor stays level, and starts the punch, with a target or
 * without. Returns 0 when it started and -1 otherwise. */
s32 begin_golem_charged_punch(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u32 dir_index;
    u16 initial_direction;
    s16 *delta_x;
    s16 *delta_y;
    s32 step_count;
    s16 tile_x;
    s16 tile_y;
    s32 direction_offset;
    s32 check_result;
    ActorRecord *target;
    s32 world_x;
    s32 next_world_x;
    s32 world_y;
    ObjectNodeHeader *copy_dest;
    s16 next_height;
    u16 direction;

    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return -1;
    }
    if (!(actor->action_flags & ACTOR_ACTION_PENDING) && (g_dungeon_status.flags & TURN_PLAYER_STEP)) {
        return -1;
    }
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }
    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    check_result = try_claim_dungeon_action_slot(actor);
    step_count = 0;
    if (check_result != 0) {
        return -1;
    }

    dir_index = FACING_DIRECTION(actor->facing);
    direction_offset = dir_index * 2;
    tile_x = sprite->tile_x;
    tile_y = sprite->tile_y;
    delta_x = &dir_step_x[dir_index];
    direction = dir_index;
    body->tail.scratch.golem.tile_x = tile_x;
    body->tail.scratch.golem.tile_y = tile_y;

    do {
        s32 step_x;
        u32 step_y;
        u16 next_y;

        delta_x = &dir_step_x[dir_index];
        world_x = tile_origin(tile_x);
        world_y = tile_origin(tile_y);
        if (check_layer_offset_height(world_x, world_y,
                           actor->ground_height, direction << 9) != 0) {
            break;
        }

        next_world_x = tile_center(tile_x + *delta_x);
        delta_y = (s16 *)((u8 *)dir_step_y + direction_offset); /* BYTES: the byte-offset sum keeps the unit; both table index spellings change it */
        next_height = sample_terrain_surface_height(next_world_x, tile_center(tile_y + *delta_y),
            actor->ground_height - HEIGHT_STEP);
        if (next_height > TERRAIN_NO_FLOOR) {
            break;
        }
        if ((u16)(next_height - actor->ground_height + 0x3F) >= 0x7F) {
            break;
        }

        step_x = (u16)*delta_x;
        step_y = (u16)*delta_y;
        step_x = (u16)(tile_x + step_x);
        step_y = (u16)(tile_y + step_y);
        target = find_eligible_entry_at_coordinates(actor, step_x, step_y);
        if (target != 0) {
            body->tail.scratch.golem.action.parts.effect_state = 2;
            body->tail.scratch.golem.action.halves.low = step_count + 1;
            actor->target = target;
            break;
        }

        step_count++;
        initial_direction = tile_x + *delta_x;
        tile_x = initial_direction;
        next_y = tile_y + *delta_y;
        tile_y = next_y;
        body->tail.scratch.golem.tile_y = next_y;
        body->tail.scratch.golem.tile_x = initial_direction;
    } while (step_count < 8);

    body->action_id = GOLEM_STATE_CHARGED_PUNCH;
    body->action_phase = 0;
    body->action_callback.handler = 0;
    body->action_timer = 8;
    actor->accuracy = 0x7E;
    actor->attack_bonus = 8;
    advance_status_timers(actor);
    actor->pending_turn_updates--;
    copy_dest = NODE_HEADER(actor);
    if (body->tail.scratch.golem.action.parts.effect_state == 2) {
        prepare_directional_attack(actor, sprite, actor->facing,
                      (s16)(step_count + 1), actor->target);
    } else {
        select_nearby_target_and_initialize_slot(copy_dest, position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    }
    return 0;
}
