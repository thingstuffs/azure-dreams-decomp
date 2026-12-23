#include "shared/entity_height_offsets.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/level.h"
#include "dungeon/system.h"
#include "dungeon/actor/state.h"

typedef struct AnimationFrame {
    u8 frame;
} AnimationFrame;
typedef struct DirectionStep {
    s16 step;
} DirectionStep;

#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/actor/state/advance_status_timers_api.h"
#include "dungeon/actor.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/level/room_count_data.h"
#include "dungeon/monster/spawn_slots.h"
#include "dungeon/data.h"
#include "dungeon.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/movement_limits.h"

/* Garuda takes the actor ahead away: the steps of update_garuda_abduct in another bank. */
void update_garuda_abduct_slot_f(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    ObjectPosition *target_motion;
    s16 saved_x;
    s16 saved_y;
    s16 launch_ticks;
    s32 tile_type;
    s16 landing_height;
    s32 direction;
    s16 tile_blocked;
    s32 reverse_angle;
    s32 attempts;
    s16 target_height;
    u32 state;
    u32 target_flags;
    s32 launch_duration;
    u32 final_y;
    u32 height_offset;
    u32 height_adjust;
    SpriteFrameState *target_sprite;
    ActorRecord *target;
    ActorRecord *target_actor;
    s16 angle_or_duration;
    u32 tile_x;
    u32 tile_y;

    target = actor->tail.scratch.garuda.target;
    state = actor->action_phase;
    target_actor = target;
    target_motion = NODE_HEADER(target)->position;
    target_sprite = NODE_HEADER(target)->sprite;
    switch (state) {
    case 0:
        actor->tail.scratch.garuda.saved_handler = target_actor->action_callback.handler;
        if (target->flags1C & ACTOR_HOVERING) {
            actor->action_state_flags |= 0x1000;
        } else {
            actor->action_state_flags &= 0xEFFF;
        }
        if (target_actor->action_state_flags & ACTION_NO_GRAVITY) {
            actor->action_state_flags |= 0x4000;
        } else {
            actor->action_state_flags &= 0xBFFF;
        }
        if (target_actor->action_state_flags & ACTION_NO_LANDING) {
            actor->action_state_flags |= 0x2000;
            target_actor->action_callback.handler = 0;
            target_flags = target->flags1C;
            target_sprite = NODE_HEADER(target)->sprite;
        } else {
            actor->action_state_flags &= 0xDFFF;
            target_actor->action_callback.handler = 0;
            target_flags = target->flags1C;
            target_sprite = NODE_HEADER(target)->sprite;
        }
        update_map_cell_flags_with_item_limit(target_sprite->tile_x, target_sprite->tile_y,
            (target_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
            (entity->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        entity->flags1C &= ~ACTOR_HOVERING;
        direction = FACING_DIRECTION(entity->facing);
        actor->action_state_flags |= ACTION_NO_GRAVITY | ACTION_NO_LANDING;
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            actor->action_timer = 0xC;
        } else if (!(target_sprite->flags & SPRITE_OFFSCREEN)) {
            actor->action_timer = 0xC;
        } else {
            actor->action_timer = 0;
            actor->action_phase = 2;
            return;
        }
        launch_duration = 0xC;
        motion->velocity_x.v = (dir_step_x[direction] << 0x16) / launch_duration;
        motion->velocity_y.v = (dir_step_y[direction] << 0x16) / actor->action_timer;
        motion->velocity_z.v = 0;
        target->flags1C &= ~ACTOR_HOVERING;
        target_actor->action_state_flags |= ACTION_NO_GRAVITY | ACTION_NO_LANDING;
        sprite->frameTable = garuda_abduct_launch_frames_slot_f;
        select_sprite_entry(sprite, garuda_abduct_launch_frames_slot_f[VIEW_DIRECTION(entity->facing)], 0);
        actor->action_phase++;
    /* fallthrough */
    case 1:
        launch_ticks = --actor->action_timer;
        if (launch_ticks == 8) {
            motion->velocity_z.v =
                ((target_motion->z.w.i - entity->ground_height - entity_height_offsets[target->species] + 0x10) << 16) / launch_ticks;
            target_actor->height_offset.parts.high = target_actor->height_offset.parts.high + target->ground_height;
            target->ground_height = 0;
        }
        if (actor->action_timer > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = 0;
        motion->velocity_z.v = -0x40000;
        play_sound_if_enabled(0x802);
        actor->action_timer = 0x10;
        sprite->frameTable = garuda_abduct_flight_frames_slot_f;
        select_sprite_entry(sprite, garuda_abduct_flight_frames_slot_f[VIEW_DIRECTION(entity->facing)], 0);
        actor->action_phase++;
        return;
    case 2:
        motion->velocity_z.v += -0x20000;
        height_adjust = entity_height_offsets[target->species];
        target_actor->height_offset.parts.high = (motion->z.w.i + height_adjust) - 0x10;
        actor->action_timer--;
        if (actor->action_timer > 0) {
            if (!(target_sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        saved_x = target_sprite->tile_x;
        attempts = 0x40;
        reverse_angle = entity->facing;
        saved_y = target_sprite->tile_y;
        reverse_angle = (reverse_angle + ANGLE_HALF_TURN) & 0xFFF;
        direction = reverse_angle >> 9;
        /* Search up to 63 alternative tile pairs, then restore the original tile. */
        for (;;) {
            attempts -= 1;
            if (attempts <= 0) {
                target_sprite->tile_x = saved_x;
                target_sprite->tile_y = saved_y;
                goto commit_tile_positions;
            }
            tile_type = select_dungeon_spawn_tile(&target_sprite->tile_x, &target_sprite->tile_y);
            if (tile_type < 0) {
                continue;
            }
            if (tile_type == reference_tile_object.room_index && dungeon_room_count >= 2) {
                continue;
            }
            tile_blocked = is_neighbor_tile_blocked(target_sprite->tile_x, target_sprite->tile_y, direction);
            if (tile_blocked != 0) {
                continue;
            }
            target_sprite->room_index = tile_type;
            sprite->room_index = tile_type;
            sprite->tile_x = target_sprite->tile_x + dir_step_x[direction];
            sprite->tile_y = target_sprite->tile_y + dir_step_y[direction];
            landing_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                motion->z.w.i - 0x80);
            entity->ground_height = landing_height;
            if (landing_height > TERRAIN_NO_FLOOR) {
                continue;
            }
            target_height = sample_terrain_surface_height(tile_center(target_sprite->tile_x),
                tile_center(target_sprite->tile_y),
                motion->z.w.i - 0x80);
            target->ground_height = target_height;
            if (target_height > TERRAIN_NO_FLOOR) {
                continue;
            }
            if (entity->ground_height == target_height) {
                break;
            }
        }
commit_tile_positions:
        motion->x.v = target_motion->x.v = (target_sprite->tile_x * 64 + TILE_SIZE / 2) << 16;
        motion->y.v = target_motion->y.v = (target_sprite->tile_y * 64 + TILE_SIZE / 2) << 16;
        motion->z.v = (target->ground_height - 0x100) << 0x10;
        target_actor->height_offset.value = actor->height_offset.value;
        actor->action_timer = 8;
        motion->velocity_z.v = ((entity->ground_height << 0x10)
            - motion->z.v) / actor->action_timer;
        sprite->frameTable = garuda_abduct_flight_frames_slot_f;
        select_sprite_entry(sprite, garuda_abduct_flight_frames_slot_f[VIEW_DIRECTION(entity->facing)], 0);
        refresh_actor_proximity_state(entity);
        refresh_actor_proximity_state(target);
        actor->action_phase++;
        return;
    case 3:
        target_actor->height_offset.parts.high = actor->height_offset.parts.high + 0x40;
        if (actor->height_offset.parts.high < 0) {
            actor->action_timer--;
            if (actor->action_timer > 0) {
                return;
            }
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        actor->height_offset.value = 0;
        target_actor->height_offset.value = 0;
        if (actor->action_state_flags & 0x1000) {
            target->flags1C |= ACTOR_HOVERING;
        }
        if (!(actor->action_state_flags & 0x4000)) {
            target_actor->action_state_flags &= ~ACTION_NO_GRAVITY;
        }
        if (!(actor->action_state_flags & 0x2000)) {
            target_actor->action_state_flags &= ~ACTION_NO_LANDING;
        }
        entity->flags1C |= ACTOR_REFRESH_GROUND;
        target->flags1C |= ACTOR_REFRESH_GROUND;

        angle_or_duration = entity->facing;
        motion->velocity_z.v = 0;
        actor->action_timer = 8;
        direction = FACING_DIRECTION(angle_or_duration);
        angle_or_duration = 8;
        motion->velocity_x.v = -(dir_step_x[direction] << 0x16) / angle_or_duration;
        motion->velocity_y.v = -(dir_step_y[direction] << 0x16) / actor->action_timer;
        target_motion->velocity_z.v = 0;
        motion->velocity_z.v = 0;
        actor->action_phase++;
        return;
    case 4:
        actor->action_timer--;
        if (actor->action_timer > 0) {
            if (!(target_sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        motion->x.v = (sprite->tile_x * 64 + TILE_SIZE / 2) << 16;
        final_y = sprite->tile_y;
        motion->velocity_x.v = motion->velocity_y.v = 0;
        motion->y.v = (final_y * 64 + TILE_SIZE / 2) << 16;
        target_actor->action_callback.handler = actor->tail.scratch.garuda.saved_handler;
        spend_actor_mp(entity, MP_POINTS(1));
        actor->action_callback.handler = garuda_slot_f_action_callback;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        advance_status_timers(entity);
        actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);

        entity->flags1C |= ACTOR_HOVERING;
        cycle_map_cell_flags(sprite->tile_x, sprite->tile_y, (entity->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        cycle_map_cell_flags(target_sprite->tile_x, target_sprite->tile_y,
            (target->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        sprite->frameTable = garuda_abduct_idle_frames_slot_f;
        select_sprite_entry(sprite, garuda_abduct_idle_frames_slot_f[VIEW_DIRECTION(entity->facing)], 0);
        entity->pending_turn_updates = 0;
        entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        actor->action_phase++;
    /* fallthrough */
    default:
        return;
    }
}
