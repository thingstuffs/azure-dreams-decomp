#include "shared/actor_status_flags.h"
#include "shared/record_ptrs.h"
#include "common.h"
#include "dungeon/monster/kid.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "sdk/libc.h"
#include "dungeon/monster/kid_frames.h"

typedef u32 az_uptr;





#include "dungeon/data.h"
#include "shared/actor_action_flags.h"

/* Updates an actor's staged movement, particle effects, and return to its tile. */
/* Animates a backward leap and forward strike with particle trails, resolves damage, then recenters and
 * spends MP. */
void update_staged_actor_movement(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *tile, ActorRecord *actor)
{
    s32 particle_x_offset;
    u8 *move_frames;
    s32 move_angle;
    s32 move_direction;
    u8 *idle_frames;
    s32 idle_angle;
    s32 idle_direction;
    s32 heading_byte;
    s32 direction_offset;
    s32 return_speed;
    s32 return_speed_2;
    s32 state;
    s32 random_offset;
    u16 flags;
    s32 vertical_speed;
    s32 origin_x;
    s32 origin_y;
    s32 x_speed;
    s32 y_speed;
    s32 z_speed;
    s32 color;
    void *sprite_source;
    SpriteSourceEntry *sprite_data;
    s32 x_step;
    s32 y_step;
    s32 particle_y;
    s32 heading_raw;
    ObjectNodeHeader *particle;
    KidTrailParticleBody *particle_motion;
    SpriteFrameState *sprite;
    u8 *x_step_entry;
    u8 *x_step_base;

    heading_raw = ((u16)actor->facing);
    x_step_entry = (u8 *)dir_step_x;
    heading_byte = (u32)heading_raw >> 8;
    direction_offset = heading_byte & 0xE;
    x_step_base = x_step_entry;
    x_step = *(s16 *)(direction_offset + x_step_base); /* BYTES: the offset is added to the table address by hand; indexing the table adds them in the other order. */
    y_step = dir_step_y[direction_offset >> 1];
    action->action_timer--;

    if ((u32)(action->action_phase - 1) < 3U) {
        heading_byte = 15;
        particle_x_offset = (x_step << 5) - 8;
        do {
            particle = allocate_list_node(0x312, &scene_object_list_anchor.next);
            if (particle != NULL) {
                register_node(particle, project_sprite_chain);
                particle_motion = NODE_BODY(particle);
                particle->update_callback = D_801743EC;
                sprite = particle->sprite;
                if (action->action_phase < 3U) {
                    particle_motion->translation.vx = ((u16) motion->x.w.i) + (rand() & 0xF) - 8;
                    random_offset = rand();
                    origin_x = -0x500;
                    particle_y = ((u16) motion->y.w.i);
                    random_offset &= 0xF;
                    particle_motion->rotation.vy = origin_x;
                    particle_y += random_offset;
                    particle_y -= 8;
                } else {
                    particle_motion->translation.vx = ((u16) motion->x.w.i) + (rand() & 0xF) + particle_x_offset;
                    random_offset = rand();
                    origin_x = -0x200;
                    particle_y = ((u16) motion->y.w.i);
                    random_offset &= 0xF;
                    particle_motion->rotation.vy = origin_x;
                    particle_y += random_offset;
                    random_offset = (y_step << 5) - 8;
                    particle_y += random_offset;
                }
                particle_motion->translation.vy = particle_y;
                particle_motion->translation.vz = ((u16) motion->z.w.i) + 8;
                particle_motion->rotation.vx = rand();
                heading_raw = ((u16)actor->facing);
                color = 0x00C00000;
                particle_motion->phase = 0;
                particle_motion->trail_parameter = 0;
                particle_motion->rotation.vz = heading_raw;
                sprite->scale_y = 0x1000;
                sprite->scale_x = 0x1000;
                sprite->tpage_abr = 0x60;
                sprite_data = directional_effect_entries;
                sprite->frame_entry = sprite_data;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite_source = sprite_data->source;
                color |= 0xC0C0;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = color;
                sprite->source = sprite_source;
            }
            heading_byte--;
        } while (heading_byte >= 0);
    }

    state = action->action_phase;
    switch (state) {
    case 0:
        flags = tile->flags;
        if (flags & SPRITE_OFFSCREEN) {
            action->action_phase = 0xFF;
            tile->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, tile, actor->facing, 1);
            return;
        }
        if (flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            move_frames = kid_backward_leap_direction_frames;
            (tile->frameTable) = move_frames;
            move_angle = g_game_work.view.camera_rotation.parts.viewAngle + actor->facing;
            move_direction = ((move_angle + 0x100) >> 9) & 7;
            select_sprite_entry(tile, move_frames[move_direction], 0);
            motion->velocity_x.v = (-x_step) << 0x12;
            motion->velocity_y.v = (-y_step) << 0x12;
            action->action_state_flags |= 8;
            actor->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
            actor->flags1C &= 0xFFFBFFFF;
            action->action_timer = 4;
            motion->velocity_z.v = 0xFFFC0000;
            action->action_phase++;
            return;
        }
        return;

    case 1:
        vertical_speed = motion->velocity_z.v;
        motion->velocity_z.v = vertical_speed + (vertical_speed >> 2);
        if (action->action_timer <= 0) {
            action->action_timer = 3;
            action->action_phase++;
            return;
        }
        return;

    case 2:
        x_speed = motion->velocity_x.v;
        y_speed = motion->velocity_y.v;
        motion->velocity_x.v = x_speed - (x_speed >> 2);
        z_speed = motion->velocity_z.v;
        motion->velocity_y.v = y_speed - (y_speed >> 2);
        motion->velocity_z.v = z_speed - (z_speed >> 2);
        if (action->action_timer <= 0) {
            action->action_timer = 7;
            motion->velocity_x.v = x_step << 0x12;
            motion->velocity_y.v = y_step << 0x12;
            motion->velocity_z.v = 0x30000;
            play_sound_if_enabled(0x80E);
        } else {
            return;
        }
        action->action_phase++;
        return;

    case 3:
        motion->velocity_x.v += x_step << 0x12;
        motion->velocity_y.v += y_step << 0x12;
        if (action->action_timer < 2) {
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
        }
        if (action->action_timer == 1) {
            resolve_attack_damage_and_effects(actor, tile, actor->facing, 1);
            play_sound_if_enabled(0x808);
        }
        if (action->action_timer <= 0) {
            motion->velocity_z.v = 0xFFF60000;
            action->action_timer = 0x14;
            action->action_phase = 0xFF;
        }
        return;

    case 0xFF:
        return_speed_2 = tile->tile_x << 6;
        origin_x = motion->x.w.i - 0x20;
        return_speed_2 -= origin_x;
        return_speed_2 <<= 0xF;
        return_speed_2 >>= 1;
        motion->velocity_x.v = return_speed_2;
        return_speed = tile->tile_y << 6;
        origin_y = motion->y.w.i - 0x20;
        return_speed -= origin_y;
        return_speed <<= 0xF;
        return_speed >>= 1;
        motion->velocity_y.v = return_speed;
        if (action->action_timer >= 0xA) {
            motion->velocity_z.v += 0x10000;
        } else {
            motion->velocity_z.v = -action->height_offset.parts.high << 0xD;
        }
        if (action->action_timer > 0 && !(tile->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        actor->flags1C |= 0x40000;
        set_record_integer_tile_center(motion, tile->tile_x, tile->tile_y);
        spend_actor_mp(actor, 0x100);
        action->unk_8C.handler = update_kid_behavior;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        motion->velocity_z.v = 0;
        action->action_state_flags &= 0xFFF7;
        actor->flags1C |= ACTOR_GROUNDED;
        action->tail.scratch.kid.bob_frame = 7;
        idle_frames = kid_alt_direction_frames;
        (tile->frameTable) = idle_frames;
        idle_angle = g_game_work.view.camera_rotation.parts.viewAngle + actor->facing;
        idle_direction = ((idle_angle + 0x100) >> 9) & 7;
        select_sprite_entry(tile, idle_frames[idle_direction], 2);
        if (actor->pending_turn_updates == 0) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }
        return;

    default:
        return;
    }
    return;
}
