#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/runtime_dispatch.h"
#include "shared/sprite_frame_state.h"

#include "common.h"
#include "shared/dir_step.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/item.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"
#include "dungeon/level.h"
#include "engine/texture.h"
#include "dungeon/data.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/sprite/beldo_pulse_data.h"
#include "engine/texture/select_indirect_table_entry_api.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "slus.h"



static __inline__ Resource10DirectionOffset *script_direction_at(Resource10DirectionOffset *base, u16 angle) {
    return &base[(angle >> 9) & 7];
}

s32 ground_items_lack_special_pair();

/* Advances a scripted movement sequence and updates the sprite facing. */
/* Runs Beldo's timed leaps, turns, and sprite effects, changes map flags, and saves party state for a
 * scene change. */
void advance_linked_actor_motion_script(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite) {
    Table32 offset_table;
    Table32 direction_table;
    s16 right_angle;
    s16 quarter_turn;
    s16 sprite_dir;
    s16 turn_frame;
    s16 spin_frame;
    s16 owner_height;
    s16 turn_value;
    s16 facing_angle;
    s32 speed;
    MapGrid *map_info;
    TerrainMapCell *map_tiles;
    u16 left_angle;
    u16 wait_frame;
    u16 arc_frame;
    u16 bounce_frame;
    u16 spin_up_frame;
    u16 wobble_frame;
    u16 frame_or_height;
    u16 pause_frame;
    u16 turned_angle;
    u16 old_angle;
    s32 phase;
    s32 hop_vel_y;
    s32 launch_vel_y;
    ActorRecord *target_state;
    s32 launch_vel_z;
    s32 hop_vel_z;
    ActorRecord *owner_state;
    ObjectPosition *target_pos;
    s32 angle_tmp;
    s32 pos_x;
    s32 vel_x;
    s32 pos_y;
    s32 vel_y;
    s32 pos_x_2;
    s32 vel_x_2;
    s32 pos_y_2;
    s32 vel_y_2;
    s32 height_offset;
    u16 next_frame;
    u16 next_bounce_frame;

    offset_table = *&beldo_direction_steps;
    direction_table = *&beldo_script_velocity_steps;
    map_info = &g_game_work.map;
    map_tiles = map_info->cells;
    owner_state = NODE_BODY(beldo_script_node);
    advance_sprite_animation_and_textures(sprite);
    phase = actor->action_id;
    target_pos = beldo_actor_nodes->position;
    target_state = NODE_BODY(beldo_actor_nodes);
    switch (phase) {
    case 0:
        wait_frame = actor->action_timer++;
        if ((s16) wait_frame >= 0x1E) {
            actor->action_timer = 0;
            actor->action_id++;
            motion->velocity_y.v = -0x80000;
        }
        update_phase_driven_motion_offset(actor, motion, sprite);
        break;
    case 1:
        motion->y.v = motion->y.v
        + motion->velocity_y.v;
        actor->action_timer++;
        if ((s16) actor->action_timer >= 0x38) {
            actor->action_timer = 0;
            actor->action_id++;
            motion->velocity_x.v = 0;
        }
        update_phase_driven_motion_offset(actor, motion, sprite);
        break;
    case 2:
        pause_frame = actor->action_timer++;
        if ((s16) pause_frame >= 0x1E) {
            actor->action_timer = 0; actor->action_id++;
        }
        update_phase_driven_motion_offset(actor, motion, sprite);
        break;
    case 3:
        actor->action_timer++;
        if ((s16) actor->action_timer == 3) {
            owner_state->facing += 0x200;
        }
        if (actor->action_timer == 4) {
            owner_state->facing += 0x200;
        }
        if (actor->action_timer == 0x12) {
            owner_state->facing -= 0x200;
        }
        if (actor->action_timer == 0x14) {
            owner_state->facing -= 0x200;
        }
        if (actor->action_timer == 0x1E) {
            actor->action_timer = 0;
            actor->action_id++;
            motion->velocity_x.v = 0;
            motion->velocity_y.v = -0x80000;
        }
        update_phase_driven_motion_offset(actor, motion, sprite);
        break;
    case 4:
        motion->y.v = motion->y.v
        + motion->velocity_y.v;
        actor->action_timer++;
        if ((s16) actor->action_timer >= 0x10) {
            actor->action_timer = 0;
            actor->action_id++;
            motion->velocity_x.v = 0;
        }
        update_phase_driven_motion_offset(actor, motion, sprite);
        break;
    case 6:
        sprite->frameTable = beldo_script_slide_direction_frames;
        select_sprite_entry(sprite, beldo_script_slide_direction_frames[VIEW_DIRECTION(owner_state->facing)], 3);
        actor->action_timer = 0;
        actor->action_id++;
        motion->velocity_x.v = 0x00020000;
        break;
    case 7:
        motion->x.v = (s32) (motion->x.v
            + motion->velocity_x.v);
        actor->action_timer++;
        if ((s16) actor->action_timer >= 8) {
            actor->action_timer = 0;
            actor->action_id++;
            motion->velocity_x.v = 0;
            sprite->flags |= SPRITE_HIDDEN;
            motion->x.w.i = motion->y.w.i = 1;
        }
        if (actor->action_timer == 3) {
            create_rotating_clipped_sprite((u32 *)(target_pos), 0);
            create_rotating_clipped_sprite((u32 *)(target_pos), 1);
            create_color_cycling_pulse(target_pos);
            create_layered_sprite_pulse(target_pos);
        }
        break;
    case 9:
        create_forward_layered_sprite_pulse(phase, target_state);
        actor->action_timer = 0;
        actor->action_id++;
        break;
    case 10:
        actor->action_timer++;
        if ((s16) actor->action_timer >= 2) {
            Resource10DirectionOffset *offset_base = (Resource10DirectionOffset *)&offset_table;
            Resource10DirectionOffset *direction_base;
            s32 angle_input_m;
            actor->action_timer = 0;
            actor->action_id++;
            sprite->flags &= ~SPRITE_HIDDEN;
            motion->x.w.i = ((u16)target_pos->x.w.i + (script_direction_at(offset_base,
                target_state->facing)->x * 0x28));
            motion->y.w.i = ((u16)target_pos->y.w.i + ((s16) script_direction_at(offset_base,
                target_state->facing)->y * 0x28));
            actor->height_offset.parts.high = -0x18;
            actor->action_count = 0;
            actor->action_work.height = 0;
            angle_input_m = (u16)target_state->facing;
            angle_tmp = angle_input_m - 0x400;
            angle_input_m = angle_tmp;
            if ((s16)angle_tmp < 0) {
                angle_input_m = angle_tmp + 0x1000;
            }
            owner_state->facing = angle_input_m;
            actor->sprite_direction = 1;
            sprite->frameTable = beldo_large_frame_set_14;
            select_sprite_entry(sprite, beldo_large_frame_set_14[VIEW_DIRECTION(owner_state->facing)], 0);
            direction_base = (Resource10DirectionOffset *)&direction_table;
            motion->velocity_x.v = (0 - (script_direction_at(direction_base, owner_state->facing)->x << 0x10));
            motion->velocity_y.v = (0 - (script_direction_at(direction_base, owner_state->facing)->y
                << 0x10));
            create_action_offset_object();
            update_phase_driven_motion_offset(actor, motion, sprite);
        }
        break;
    case 11:
        pos_x = motion->x.v;
        vel_x = motion->velocity_x.v;
        pos_y = motion->y.v;
        vel_y = motion->velocity_y.v;
        motion->x.v = pos_x + vel_x;
        motion->y.v = pos_y + vel_y;
        actor->action_timer++;
        if ((s16) actor->action_timer >= 0x14) {
            actor->action_timer = 0;
            actor->action_id++;
        }
        update_phase_driven_motion_offset(actor, motion, sprite);
        break;
    case 13:
        old_angle = owner_state->facing;
        turned_angle = old_angle + 0x200;
        owner_state->facing = turned_angle;
        if ((s16) turned_angle >= 0x1000) {
            owner_state->facing = old_angle - 0xE00;
        }
        actor->action_timer = 0;
        actor->action_id++;
        target_state->current_defense = 3;
        goto shared_tail;
    case 15:
        actor->action_timer = 0x1E;
        actor->action_id++;
                    /* fallthrough */
    case 16:
        motion->velocity_x.v = (view_reference_entity.x.v - motion->x.v) / actor->action_timer;
        motion->velocity_y.v = (view_reference_entity.y.v - motion->y.v) / actor->action_timer;
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        actor->action_timer--;
        if ((s16)actor->action_timer <= 0) {
            u8 *direction_entry;
            s32 angle_input_m;
            u32 direction_offset;
            ActionOffsetObjectBody *offset_body;
            actor->action_timer = 0;
            actor->action_id++;
            offset_body = NODE_BODY(encounter_offset_object);
            offset_body->phase = 3;
            sprite->frameTable = beldo_large_frame_set_8;
            select_sprite_entry(sprite, beldo_large_frame_set_8[VIEW_DIRECTION(owner_state->facing)], 0);
            angle_input_m = (u16)owner_state->facing;
            angle_tmp = angle_input_m + 0x200;
            angle_input_m = angle_tmp;
            if ((s16) angle_tmp >= 0x1000) {
                angle_input_m = angle_tmp - 0x1000;
            }
            direction_offset = (u16) angle_input_m >> 7;
            direction_offset &= 0x1C;
            direction_entry = (u8 *)&direction_table;
            direction_entry += direction_offset;
            motion->velocity_x.v = (((Resource10DirectionOffset *)direction_entry)->x << 0x10);
            motion->velocity_y.v = (((Resource10DirectionOffset *)direction_entry)->y << 0x10);
        }
        update_phase_driven_motion_offset(actor, motion, sprite);
        break;
    case 17:
        pos_x_2 = motion->x.v;
        vel_x_2 = motion->velocity_x.v;
        pos_y_2 = motion->y.v;
        vel_y_2 = motion->velocity_y.v;
        motion->x.v = pos_x_2 + vel_x_2;
        motion->y.v = pos_y_2 + vel_y_2;
        height_offset = (u16)actor->height_offset.parts.high;
        next_frame = actor->action_timer;
        height_offset -= 2;
        next_frame++;
        arc_frame = next_frame;
        actor->action_timer = arc_frame;
        actor->height_offset.parts.high = height_offset;
        if ((s16) arc_frame >= 0x28) {
            actor->action_timer = 0;
            actor->action_id++;
            motion->velocity_x.v = motion->velocity_y.v = 0;
        }
        turn_frame = actor->action_timer;
        if ((turn_frame == 0xA) || (turn_frame == 0x14) || (turn_frame == 0x1E)) {
            s32 angle_input_m;
            angle_input_m = (u16)owner_state->facing;
            angle_tmp = angle_input_m - 0x200;
            angle_input_m = angle_tmp;
            if ((s16)angle_tmp < 0) {
                angle_input_m = angle_tmp + 0x1000;
            }
            owner_state->facing = angle_input_m;
            if (actor->action_timer == 0x1E) {
                play_sound_if_enabled(0x81A);
            }
        }
        update_phase_driven_motion_offset(actor, motion, sprite);
        break;
    case 19:
        actor->action_timer = 0x14;
        actor->action_id++;
        map_tiles[(0x1F << map_info->shiftX) + 0x1F].flags &= 0x7FFF;
        map_tiles[(0x1F << map_info->shiftX) + 0x20].flags &= 0x7FFF;
        map_tiles[(0x1F << map_info->shiftX) + 0x21].flags &= 0x7FFF;
        map_tiles[(0x20 << map_info->shiftX) + 0x1F].flags &= 0x7FFF;
        map_tiles[(0x20 << map_info->shiftX) + 0x20].flags &= 0x7FFF;
        map_tiles[(0x20 << map_info->shiftX) + 0x21].flags &= 0x7FFF;
        map_tiles[(0x21 << map_info->shiftX) + 0x1F].flags &= 0x7FFF;
        map_tiles[(0x21 << map_info->shiftX) + 0x20].flags &= 0x7FFF;
        map_tiles[(0x21 << map_info->shiftX) + 0x21].flags &= 0x7FFF;
        motion->velocity_x.v = target_pos->x.v;
        motion->velocity_y.v = target_pos->y.v;
        motion->velocity_z.v = target_pos->z.v;
                    /* fallthrough */
    case 20:
        motion->x.v += (motion->velocity_x.v
            - motion->x.v) / actor->action_timer;
        motion->y.v += (motion->velocity_y.v
            - motion->y.v) / actor->action_timer;
        motion->z.v += (motion->velocity_z.v
            - motion->z.v) / actor->action_timer;
        actor->action_timer--;
        if ((s16)actor->action_timer <= 0) {
            actor->action_timer = 0;
            actor->action_id++;
        }
        break;
    case 21:
        if (sprite->frame_index == 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
        }
        break;
    case 22:
        if (sprite->frame_index == 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            bounce_frame = actor->action_timer;
            next_bounce_frame = bounce_frame + 1;
        } else {
            bounce_frame = actor->action_timer;
            next_bounce_frame = bounce_frame + 1;
        }
        actor->action_timer = next_bounce_frame;
        if ((u32) (bounce_frame - 0xA) < 8U) {
            actor->action_work.height = (s32) (rsin(((s32) (next_bounce_frame << 0x10) >> 8) - 0xA00)
                << 8);
            motion->z.w.i = (owner_state->ground_height
                - actor->action_work.parts.high);
        }
        spin_frame = actor->action_timer;
        if ((spin_frame == 0x19) || (spin_frame == 0x1E) || (spin_frame == 0x23) || (spin_frame == 0x28)) {
            s32 angle_input_m;
            angle_input_m = (u16)owner_state->facing;
            angle_tmp = angle_input_m - 0x200;
            angle_input_m = angle_tmp;
            if ((angle_tmp << 0x10) < 0) {
                angle_input_m = angle_tmp + 0x1000;
            }
            owner_state->facing = angle_input_m;
        }
        if (actor->action_timer >= 0x2D) {
            actor->action_timer = 0;
            actor->height_offset.parts.high = -0x18;
            actor->action_count = 0;
            actor->action_work.height = 0;
            actor->action_id++;
            motion->z.w.i = owner_state->ground_height;
        }
        break;
    case 24:
        spin_up_frame = ++actor->action_timer;
        if (((s16) spin_up_frame == 5) || ((s16) spin_up_frame == 0xA) || ((s16) spin_up_frame == 0xF)
            || ((s16) spin_up_frame == 0x14)) {
            s32 angle_input_m;
            angle_input_m = (u16)owner_state->facing;
            angle_tmp = angle_input_m - 0x200;
            angle_input_m = angle_tmp;
            if ((angle_tmp << 0x10) < 0) {
                angle_input_m = angle_tmp + 0x1000;
            }
            owner_state->facing = angle_input_m;
        }
        if (actor->action_timer >= 0x18) {
            Resource10DirectionOffset *direction_base;
            actor->action_timer = 0;
            actor->action_id++;
            sprite->frameTable = beldo_large_frame_set_8;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            select_sprite_entry(sprite, beldo_large_frame_set_8[VIEW_DIRECTION(owner_state->facing)], 0);
            direction_base = (Resource10DirectionOffset *)&direction_table;
            motion->velocity_x.v = (script_direction_at(direction_base, owner_state->facing)->x << 0x14);
            motion->velocity_y.v = (script_direction_at(direction_base, owner_state->facing)->y << 0x14);
            motion->velocity_z.v = -0x100000;
        }
        break;
    case 25:
        launch_vel_y = motion->velocity_y.v;
        launch_vel_z = motion->velocity_z.v;
        motion->x.v = (s32) (motion->x.v
            + motion->velocity_x.v);
        motion->y.v += launch_vel_y;
        motion->z.v += launch_vel_z;
        actor->action_timer++;
        if ((s16) actor->action_timer >= 0x28) {
            actor->action_timer = 0;
            actor->action_id++;
        }
        break;
    case 30:
        {
            Resource10DirectionOffset *direction_base;
            u16 angle;
            u16 direction_y;
            angle = owner_state->facing;
            direction_base = (Resource10DirectionOffset *)&direction_table;
            motion->velocity_x.v = (script_direction_at(direction_base, angle)->x << 0x13);
            direction_y = script_direction_at(direction_base, owner_state->facing)->y;
            motion->velocity_z.v = -0x50000;
            motion->velocity_y.v = (direction_y << 0x13);
            actor->action_timer = 0;
            actor->action_id++;
            break;
        }
    case 31:
        hop_vel_y = motion->velocity_y.v;
        hop_vel_z = motion->velocity_z.v;
        motion->x.v = (s32) (motion->x.v
            + motion->velocity_x.v);
        motion->y.v += hop_vel_y;
        motion->z.v += hop_vel_z;
        actor->action_timer++;
        if ((s16) actor->action_timer >= 5) {
            actor->action_timer = 0;
            actor->action_id++;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        }
        break;
    case 32:
        wobble_frame = ++actor->action_timer;
        if (((s16) wobble_frame == 2) || ((s16) wobble_frame == 8) || ((s16) wobble_frame == 0xA)
            || ((s16) wobble_frame == 0x10) || ((s16) wobble_frame == 0x12)) {
            turn_value = owner_state->facing;
            right_angle = turn_value + 0x200;
            turn_value = right_angle;
            if (right_angle >= 0x1000) {
                turn_value = right_angle - 0x1000;
            }
            owner_state->facing = turn_value;
        }
        turn_value = actor->action_timer;
        if ((turn_value == 4) || (turn_value == 6) || (turn_value == 0xC) || (turn_value == 0xE) || (turn_value == 0x14)) {
            turn_value = owner_state->facing;
            left_angle = turn_value - 0x200;
            turn_value = left_angle;
            if ((s16) left_angle < 0) {
                turn_value = left_angle + 0x1000;
            }
            owner_state->facing = turn_value;
        }
        turn_value = actor->action_timer;
        if (turn_value == 0x1A) {
            sprite->frameTable = beldo_large_frame_set_8;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            select_sprite_entry(sprite, beldo_large_frame_set_8[VIEW_DIRECTION(owner_state->facing)], 0);
        }
        if (actor->action_timer >= 0x1E) {
            actor->action_timer = 0;
            actor->action_id++;
            motion->velocity_z.v = -0x80000;
        }
        break;
    case 33:
        motion->z.v = (motion->z.v
            + motion->velocity_z.v);
        actor->action_timer++;
        if ((s16) actor->action_timer >= 0xA) {
            u8 *frame_table;

            actor->action_timer = 0;
            actor->action_id++;
            frame_or_height = ((u16) motion->z.w.i);
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            owner_height = owner_state->ground_height;
            actor->action_count = 0;
            actor->action_work.height = 0;
            actor->height_offset.parts.high = frame_or_height - owner_height;
            facing_angle = owner_state->facing;
            quarter_turn = facing_angle + 0x400;
            facing_angle = quarter_turn;
            if (quarter_turn >= 0x1000) {
                facing_angle = quarter_turn - 0x1000;
            }
            owner_state->facing = facing_angle;
            frame_table = sprite->frameTable;

            select_sprite_entry(sprite, frame_table[VIEW_DIRECTION(facing_angle)], 0);
        }
        break;
    case 34:
        {
            s16 direction_y;
            Resource10DirectionOffset *direction_base;

            actor->action_timer++;
            if (((s16)actor->action_timer & 3) == 3) {
                s32 angle_input_m;
                angle_input_m = (u16)owner_state->facing;
                angle_tmp = angle_input_m - 0x200;
                angle_input_m = angle_tmp;
                if ((angle_tmp << 0x10) < 0) {
                    angle_input_m = angle_tmp + 0x1000;
                }
                owner_state->facing = angle_input_m;
            }
            speed = ((0x61 - actor->action_timer) * 0x60000) / 97;
            direction_base = (Resource10DirectionOffset *)&direction_table;
            motion->velocity_x.v = speed * (script_direction_at(direction_base, owner_state->facing)->x);
            angle_tmp = (s32)&direction_table;
            direction_y = (s16) script_direction_at((Resource10DirectionOffset *)angle_tmp, owner_state->facing)->y;
            motion->velocity_y.v = speed * direction_y;
            motion->x.v += motion->velocity_x.v;
            motion->y.v += motion->velocity_y.v;
            if (actor->action_timer >= 0x58) {
                actor->action_timer = 0;
                actor->action_id++;
                motion->x.w.i = ((u16)view_reference_entity.x.w.i);
                motion->y.w.i = ((u16)view_reference_entity.y.w.i);
            }
        }
    /* fallthrough */
    case 5:
    case 12:
    case 14:
    case 18:
shared_tail:
        update_phase_driven_motion_offset(actor, motion, sprite);
        break;
    case 40:
        if ((s16)ground_items_lack_special_pair(phase, target_state) != 0) {
            actor->action_timer = 0;
            actor->action_id++;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
        }
        break;
    case 41:
        actor->action_timer++;
        if ((s16) actor->action_timer >= 0x3C) {
            actor->action_timer = 0;
            actor->action_id++;
        }
        break;
    case 45:
        if ((s16)ground_items_lack_special_pair(phase, target_state) != 0) {
            actor->action_timer = 0;
            actor->action_id++;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
        }
        apply_script_direction_record(actor, motion, sprite);
        update_phase_driven_motion_offset(actor, motion, sprite);
        break;
    case 46:
        actor->action_timer++;
        if ((s16) actor->action_timer >= 0x3C) {
            actor->action_timer = 0;
            actor->action_id++;
        }
        apply_script_direction_record(actor, motion, sprite);
        update_phase_driven_motion_offset(actor, motion, sprite);
        break;
    case 35:
        apply_script_direction_record(actor, motion, sprite);
        update_phase_driven_motion_offset(actor, motion, sprite);
        break;

    case 42:
        snapshot_inventory_and_familiars(((s32)dungeon_actor_ring_anchor));
        snapshot_inventory_familiar_records();
        runtime_dispatch_state.flags16 = 0x8000;
        request_scene_state_with_parameters(6, 0, 0, 0, 0x8000);
        actor->action_id++;
        break;
    case 47:
        snapshot_inventory_and_familiars(((s32)dungeon_actor_ring_anchor));
        snapshot_inventory_familiar_records();
        runtime_dispatch_state.flags16 = 0x8000;
        request_scene_state_with_parameters(6, 0, 0, 0, 0x8000);
        actor->action_id++;
        break;
    case 48:
    default:
            break;
    }
    if (beldo_script_node != 0) {
        u16 sprite_flags;

        sprite_dir = VIEW_DIRECTION(owner_state->facing);
        if (actor->sprite_direction != sprite_dir) {
            u8 *frame_table = sprite->frameTable;

            select_indirect_table_entry(sprite, frame_table[sprite_dir],
                sprite->frame_index);
            actor->sprite_direction = sprite_dir;
        }
        if (dir_sprite_flag[sprite_dir] != 0) {
            sprite_flags = sprite->flags | SPRITE_FLIP_X;
        } else {
            sprite_flags = sprite->flags & ~SPRITE_FLIP_X;
        }
        sprite->flags = sprite_flags;
    }

}
