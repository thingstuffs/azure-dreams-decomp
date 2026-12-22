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

/* Updates paired actor movement, tile placement, animations, and restored flags. */
void restore_bank_actor_callback(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    ObjectPosition *partner_motion;
    s16 saved_x;
    s16 saved_y;
    s32 partner_tile_mask;
    s32 tile_mask;
    s32 restore_tile_mask;
    s32 restore_partner_mask;
    s16 launch_ticks;
    s32 tile_type;
    s16 landing_height;
    s32 direction;
    s32 tile_blocked;
    s32 reverse_angle;
    s32 attempts;
    u16 partner_height;
    u32 state;
    u32 angle;
    u32 partner_flags;
    u32 entity_flags;
    u32 actor_flags;
    u32 cleared_flags;
    u32 sprite_grounded;
    u32 partner_x;
    u32 partner_y;
    u32 sprite_x;
    u32 sprite_y;
    s32 launch_duration;
    s32 x_velocity;
    s32 y_velocity;
    u32 final_x;
    u32 final_y;
    void *reset_entity;
    void *finish_entity;
    ActorActionHandler next_handler;
    u32 height_value;
    u32 height_offset;
    u32 height_adjust;
    s32 world_coord;
    u8 *anim_table0;
    u8 *anim_table1;
    u8 *anim_table2;
    u8 *anim_table3;
    u8 *launch_anim;
    u32 fall_anim;
    u8 *rise_anim;
    u8 *idle_anim;
    s16 *angle_or_count;
    void *tile_x_ptr;
    SpriteFrameState *partner_sprite;
    ActorRecord *partner;
    ActorRecord *partner_actor;
    s16 angle_or_duration;
    s32 return_step_offset;
    u32 restored_flags;
    u32 tile_x;
    u32 tile_y;
    u32 partner_side_flags;
    u32 partner_tile_x;
    u32 partner_tile_y;

    partner = actor->tail.scratch.garuda.partner;
    state = actor->action_phase;
    partner_actor = partner;
    partner_motion = NODE_HEADER(partner)->position;
    partner_sprite = NODE_HEADER(partner)->sprite;
    switch (state) {
    case 0:
        actor->tail.scratch.garuda.saved_handler = partner_actor->action_callback.handler;
        if (partner->flags1C & ACTOR_HOVERING) {
            actor->action_state_flags |= 0x1000;
        } else {
            actor->action_state_flags &= 0xEFFF;
        }
        if (partner_actor->action_state_flags & 8) {
            actor->action_state_flags |= 0x4000;
        } else {
            actor->action_state_flags &= 0xBFFF;
        }
        if (partner_actor->action_state_flags & 4) {
            actor->action_state_flags |= 0x2000;
            partner_actor->action_callback.handler = 0;
            partner_flags = partner->flags1C;
            partner_sprite = NODE_HEADER(partner)->sprite;
        } else {
            actor->action_state_flags &= 0xDFFF;
            partner_actor->action_callback.handler = 0;
            partner_flags = partner->flags1C;
            partner_sprite = NODE_HEADER(partner)->sprite;
        }
        partner_flags &= ACTOR_PLAYER_SIDE;
        partner_x = partner_sprite->tile_x;
        partner_y = partner_sprite->tile_y;
        partner_tile_mask = 0x3000;
        if (partner_flags) {
            partner_tile_mask = 0x300;
        }
        update_map_cell_flags_with_item_limit(partner_x, partner_y, partner_tile_mask);
        sprite_x = sprite->tile_x;
        entity_flags = entity->flags1C;
        entity_flags &= ACTOR_PLAYER_SIDE;
        tile_mask = 0x3000;
        sprite_y = sprite->tile_y;
        if (entity_flags) {
            tile_mask = 0x300;
        }
        update_map_cell_flags_with_item_limit(sprite_x, sprite_y, tile_mask);
        angle = -0x50000;
        cleared_flags = entity->flags1C;
        angle |= 0xFFFF;
        cleared_flags &= angle;
        entity->flags1C = cleared_flags;
        actor_flags = actor->action_state_flags;
        angle = (u16)entity->facing;
        actor_flags |= 0xC;
        angle >>= 9;
        actor->action_state_flags = actor_flags;
        sprite_grounded = sprite->flags;
        sprite_grounded &= SPRITE_OFFSCREEN;
        direction = angle & 7;
        if (!sprite_grounded) {
            actor->action_timer = 0xC;
        } else if (!(partner_sprite->flags & SPRITE_OFFSCREEN)) {
            actor->action_timer = 0xC;
        } else {
            actor->action_timer = 0;
            actor->action_phase = 2;
            return;
        }
        x_velocity = dir_step_x[direction];
        launch_duration = 0xC;
        x_velocity <<= 0x16;
        x_velocity = x_velocity / launch_duration;
        motion->velocity_x.v = x_velocity;
        y_velocity = dir_step_y[direction];
        y_velocity <<= 0x16;
        y_velocity = y_velocity / (s16) actor->action_timer;
        motion->velocity_z.v = 0;
        motion->velocity_y.v = y_velocity;
        partner->flags1C &= ~ACTOR_HOVERING;
        partner_actor->action_state_flags |= 0xC;
        anim_table0 = paired_move_start_direction_frames;
        angle_or_count = &g_game_work.view.camera_rotation.parts.viewAngle;
        sprite->frameTable = anim_table0;
        launch_anim = anim_table0 + (((s32) (*angle_or_count + entity->facing + 0x100) >> 9) & 7);
        select_sprite_entry(sprite, *launch_anim, 0);
        actor->action_phase++;
    /* fallthrough */
    case 1:
        launch_ticks = --actor->action_timer;
        if (launch_ticks == 8) {
            height_offset = entity_height_offsets[partner->species];
            height_value = partner_motion->z.w.i;
            motion->velocity_z.v = (s32) ((s32) ((((height_value - entity->ground_height) - height_offset) + 0x10)
                << 0x10) / launch_ticks);
            partner_actor->height_offset.parts.high = partner_actor->height_offset.parts.high + partner->ground_height;
            partner->ground_height = 0;
        }
        if (actor->action_timer > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = 0;
        motion->velocity_z.v = -0x40000;
        play_sound_if_enabled(0x802);
        fall_anim = 0x10;
        anim_table1 = paired_move_fall_rise_direction_frames;
        actor->action_timer = fall_anim;
        angle_or_count = &g_game_work.view.camera_rotation.parts.viewAngle;
        sprite->frameTable = anim_table1;
        select_sprite_entry(sprite, anim_table1[((s32) (*angle_or_count + entity->facing + 0x100) >> 9) & 7], 0);
        actor->action_phase++;
        return;
    case 2:
        motion->velocity_z.v += -0x20000;
        height_adjust = entity_height_offsets[partner->species];
        partner_actor->height_offset.parts.high = (motion->z.w.i + height_adjust) - 0x10;
        actor->action_timer--;
        if ((s16)actor->action_timer > 0) {
            if (!(partner_sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        saved_x = partner_sprite->tile_x;
        attempts = 0x40;
        reverse_angle = entity->facing;
        saved_y = partner_sprite->tile_y;
        reverse_angle = (reverse_angle + 0x800) & 0xFFF;
        direction = reverse_angle >> 9;
        /* Search up to 63 alternative tile pairs, then restore the original tile. */
        for (;;) {
            attempts -= 1;
            tile_x_ptr = &partner_sprite->tile_x;
            if (attempts <= 0) {
                partner_sprite->tile_x = saved_x;
                partner_sprite->tile_y = saved_y;
                goto commit_tile_positions;
            }
            tile_type = (s16) select_dungeon_spawn_tile(tile_x_ptr, &partner_sprite->tile_y);
            if (tile_type < 0) {
                continue;
            }
            if (tile_type == reference_tile_object.room_index) {
                angle_or_count = &dungeon_room_count;
                if (*angle_or_count >= 2) {
                    continue;
                }
            }
            tile_blocked = is_neighbor_tile_blocked(partner_sprite->tile_x, partner_sprite->tile_y, direction);
            if ((s16)tile_blocked != 0) {
                continue;
            }
            partner_sprite->room_index = tile_type;
            sprite->room_index = tile_type;
            sprite->tile_x = partner_sprite->tile_x + dir_step_x[direction];
            sprite->tile_y = partner_sprite->tile_y + dir_step_y[direction];
            landing_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                motion->z.w.i - 0x80);
            entity->ground_height = landing_height;
            if (landing_height >= 0x201) {
                continue;
            }
            partner_height = sample_terrain_surface_height(tile_center(partner_sprite->tile_x),
                tile_center(partner_sprite->tile_y),
                motion->z.w.i - 0x80);
            partner->ground_height = partner_height;
            if ((s16) partner_height >= 0x201) {
                continue;
            }
            if (entity->ground_height == (s16) partner_height) {
                break;
            }
        }
commit_tile_positions:
        world_coord = partner_sprite->tile_x;
        world_coord = ((world_coord << 6) + 0x20) << 0x10;
        partner_motion->x.v = world_coord;
        motion->x.v = world_coord;
        world_coord = partner_sprite->tile_y;
        world_coord = ((world_coord << 6) + 0x20) << 0x10;
        partner_motion->y.v = world_coord;
        motion->y.v = world_coord;
        motion->z.v = (s32) ((partner->ground_height - 0x100) << 0x10);
        partner_actor->height_offset.value = (s32) actor->height_offset.value;
        actor->action_timer = 8;
        motion->velocity_z.v = (s32) ((s32) ((entity->ground_height << 0x10)
            - motion->z.v) / (s16) actor->action_timer);
        anim_table2 = paired_move_fall_rise_direction_frames;
        angle_or_count = &g_game_work.view.camera_rotation.parts.viewAngle;
        /* BYTES: the plain member store `sprite->frameTable = anim_table2;` changes the unit (per-site trial) */
        *(u8 **)&sprite->frameTable = anim_table2;
        rise_anim = anim_table2 + (((s32) (*angle_or_count + entity->facing + 0x100) >> 9) & 7);
        select_sprite_entry(sprite, *rise_anim, 0);
        refresh_actor_proximity_state(entity);
        refresh_actor_proximity_state(partner);
        actor->action_phase++;
        return;
    case 3:
        partner_actor->height_offset.parts.high = actor->height_offset.parts.high + 0x40;
        if ((s16) actor->height_offset.parts.high < 0) {
            actor->action_timer--;
            if ((s16)actor->action_timer > 0) {
                return;
            }
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        actor->height_offset.value = 0;
        partner_actor->height_offset.value = 0;
        if (actor->action_state_flags & 0x1000) {
            partner->flags1C |= ACTOR_HOVERING;
        }
        if (!(actor->action_state_flags & 0x4000)) {
            partner_actor->action_state_flags &= 0xFFF7;
        }
        if (!(actor->action_state_flags & 0x2000)) {
            partner_actor->action_state_flags &= 0xFFFB;
        }
        entity->flags1C |= ACTOR_REFRESH_GROUND;
        partner->flags1C |= ACTOR_REFRESH_GROUND;

        angle_or_duration = (u16)entity->facing;
        motion->velocity_z.v = 0;
        actor->action_timer = 8;
        direction = angle_or_duration >> 8;
        return_step_offset = direction & 0xE;
        angle_or_duration = 8;
        motion->velocity_x.v = -(((DirectionStep *)((u8 *)dir_step_x + return_step_offset))->step << 0x16) / angle_or_duration;
        motion->velocity_y.v = -(((DirectionStep *)((u8 *)dir_step_y + return_step_offset))->step << 0x16) / actor->action_timer;
        partner_motion->velocity_z.v = 0;
        motion->velocity_z.v = 0;
        actor->action_phase++;
        return;
    case 4:
        actor->action_timer--;
        if ((s16)actor->action_timer > 0) {
            if (!(partner_sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        final_x = sprite->tile_x;
        final_x = ((final_x << 6) + 0x20) << 0x10;
        motion->x.v = final_x;
        final_y = sprite->tile_y;
        reset_entity = entity;
        motion->velocity_x.v = motion->velocity_y.v = 0;
        final_y = ((final_y << 6) + 0x20) << 0x10;
        motion->y.v = final_y;
        partner_actor->action_callback.handler = actor->tail.scratch.garuda.saved_handler;
        spend_actor_mp(reset_entity, 0x100);
        next_handler = garuda_slot_f_action_callback;
        actor->action_callback.handler = next_handler;
        finish_entity = entity; g_dungeon_status.activity_counts.parts.pending_action_count--;
        advance_status_timers(finish_entity);
        actor->action_state_flags &= 0xFFF3;

        restored_flags = entity->flags1C;
        restored_flags |= 0x40000;
        entity->flags1C = restored_flags;
        restored_flags &= ACTOR_PLAYER_SIDE;
        tile_x = sprite->tile_x;
        tile_y = sprite->tile_y;
        restore_tile_mask = 0x3000;
        if (restored_flags) {
            restore_tile_mask = 0x300;
        }
        cycle_map_cell_flags(tile_x, tile_y, restore_tile_mask);

        partner_side_flags = partner->flags1C;
        partner_tile_x = partner_sprite->tile_x;
        partner_tile_y = partner_sprite->tile_y;
        partner_side_flags &= ACTOR_PLAYER_SIDE;
        restore_partner_mask = 0x3000;
        if (partner_side_flags) {
            restore_partner_mask = 0x300;
        }
        cycle_map_cell_flags(partner_tile_x, partner_tile_y, restore_partner_mask);
        anim_table3 = paired_move_idle_direction_frames;
        angle_or_count = &g_game_work.view.camera_rotation.parts.viewAngle;
        sprite->frameTable = anim_table3;
        idle_anim = anim_table3 + (((s32) (*angle_or_count + entity->facing + 0x100) >> 9) & 7);
        select_sprite_entry(sprite, *idle_anim, 0);
        entity->pending_turn_updates = 0;
        entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        actor->action_phase++;
    /* fallthrough */
    default:
        return;
    }
}
