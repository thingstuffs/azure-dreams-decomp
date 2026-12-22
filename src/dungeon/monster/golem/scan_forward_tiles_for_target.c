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


/* Scan up to eight tiles ahead for a valid target and update the entity action state. */
s32 scan_forward_tiles_for_target(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u32 dir_index;
    u16 initial_direction;
    s16 *delta_x;
    s16 *delta_y;
    s32 step_count;
    u16 tile_x;
    u16 tile_y;
    s32 signed_x;
    s32 signed_y;
    s32 direction_offset;
    s32 check_result;
    ActorRecord *target;
    s32 world_x;
    s32 next_world_x;
    s32 world_y;
    ObjectNodeHeader *copy_dest;
    s16 next_height;
    u16 direction;

    actor->movement_queue_state &= 0x7F;
    if (g_dungeon_status.flags & 0x2000) {
        return -1;
    }
    if (!(actor->action_flags & ACTOR_ACTION_PENDING) && (g_dungeon_status.flags & 8)) {
        return -1;
    }
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }
    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, 8, 0x300);
    check_result = try_claim_dungeon_action_slot(actor);
    step_count = 0;
    if ((s16)check_result != 0) {
        return -1;
    }

    dir_index = (actor->facing >> 9) & 7;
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
        signed_x = (s16)tile_x;
        world_x = tile_origin(signed_x);
        signed_y = (s16)tile_y;
        world_y = tile_origin(signed_y);
        if (check_layer_offset_height(world_x, world_y,
                           actor->ground_height, direction << 9) != 0) {
            break;
        }

        next_world_x = tile_center(signed_x + *delta_x);
        delta_y = (s16 *)((u8 *)dir_step_y + direction_offset); /* BYTES: the byte-offset sum keeps the unit; both table index spellings change it */
        next_height = sample_terrain_surface_height(next_world_x, tile_center(signed_y + *delta_y),
            actor->ground_height - 0x20);
        if (next_height >= 0x201) {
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
        initial_direction = (u32)(tile_x + (u16)*delta_x);
        tile_x = (s32)initial_direction;
        next_y = tile_y + (u16)*delta_y;
        tile_y = next_y;
        body->tail.scratch.golem.tile_y = next_y;
        body->tail.scratch.golem.tile_x = (s32)initial_direction;
    } while (step_count < 8);

    body->action_id = GOLEM_STATE_RANGED_ATTACK;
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
        select_nearby_target_and_initialize_slot(copy_dest, position, 8, 0x300);
    }
    return 0;
}
