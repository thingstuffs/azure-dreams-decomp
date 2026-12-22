#include "slus.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/garuda.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "engine/texture.h"
#include "dungeon/actor.h"
#include "sdk/libgte.h"



struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "shared/actor_status_flags.h"

/* Updates object callbacks, movement, facing, and terrain-relative height. */
void update_garuda_actor(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorActionHandler update_callback;
    s32 old_x;
    s32 velocity_x;
    s32 old_y;
    s32 velocity_y;
    ActorRecord *state = body;
    s32 mode_or_dir;
    s32 direction;
    u32 value_bits;
    u32 state_mask_a;
    u32 state_mask_b;
    ActorActionHandler callback;
    s32 height_offset;
    s16 floor_delta;
    u16 part_flags;
    u16 bob_phase;
    s32 bob_offset;
    u8 direction_flag;
    s16 saved_mode;

    if (g_dungeon_status.flags & 0x2000) {
        callback = body->unk_8C.handler;
        if (callback == update_creature_animation_action) {
            void *entry_obj = body;
            callback(entry_obj, motion, sprite, entry_obj);
            return;
        } else {
            (body->movement_queue_state) &= 0x7F;
            return;
        }
    }

    saved_mode = body->pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(body, motion, sprite, body) != 0) {
        return;
    }

    update_callback = body->unk_8C.handler;
    if (update_callback != 0) {
        update_callback(body, motion, sprite, body);
    }
    garuda_callbacks[(body->action_id)](body, motion, sprite, body);
    if (saved_mode != (body->pending_turn_updates)) {
        try_move_actor_to_valid_position(body, motion, sprite, body);
    }

    old_x = motion->x.v;
    velocity_x = motion->velocity_x.v;
    old_y = motion->y.v;
    velocity_y = motion->velocity_y.v;
    motion->x.v = old_x + velocity_x;
    motion->y.v = old_y + velocity_y;

    if (!((body->flags1C) & 0x40000) &&
        !((body->action_state_flags) & 8)) {
        motion->velocity_z.v += ((body->fall_ticks)) * 0x14000;
        (body->fall_ticks) += 1;
    } else {
        (body->fall_ticks) = 0;
    }

    (body->height_offset.value) += motion->velocity_z.v;
    part_flags = sprite->flags;
    if (!(part_flags & SPRITE_OFFSCREEN)) {
        value_bits = g_game_work.view.camera_rotation.parts.viewAngle +
            state->facing + 0x100;
        direction = ((s32)value_bits >> 9) & 7;
        mode_or_dir = (u16)direction;
        mode_or_dir = (s16)mode_or_dir;
        if ((body->sprite_direction) != mode_or_dir) {
            u8 *facing_frames = sprite->frameTable;
            select_indirect_table_entry(sprite,
                facing_frames[mode_or_dir],
                sprite->frame_index);
            (body->sprite_direction) = direction;
        }
        direction_flag = dir_sprite_flag[mode_or_dir];
        if (direction_flag != 0) {
            value_bits = sprite->flags | SPRITE_FLIP_X;
        } else {
            value_bits = sprite->flags & ~SPRITE_FLIP_X;
        }

        sprite->flags = value_bits;

        apply_monster_koyaw_data(state->flags1C, &sprite->color.c.r);
        if (!(state->flags1C & ACTOR_PARALYZED)) {
            if (!(sprite->flags & 0x40)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            state->flags1C &= 0xFFFBFFFF;
        }
        state_mask_a = 0xF7FFFFFF;
        mode_or_dir = (state->flags1C &= state_mask_a);
        if (!(mode_or_dir & 0x40000)) {
            s16 landing_delta;
            s32 landing_offset;
            landing_offset = (body->unk_A4.value);
            (body->tail.scratch.garuda.bob_phase) = 0;
            (body->unk_A4.value) = 0;
            (body->height_offset.value) -= landing_offset;
            if (!((body->action_state_flags) & 8)) {
                landing_delta = sample_terrain_surface_height((u16)motion->x.w.i,
                    (u16)motion->y.w.i,
                            state->ground_height - 0x20) -
                        state->ground_height;
                if (landing_delta < (body->height_offset.parts.high)) {
                    (body->height_offset.parts.high) = landing_delta;
                    (body->fall_ticks) = 0;
                    motion->velocity_z.v = 0;
                    state->flags1C |= ACTOR_GROUNDED;
                }
            }
        } else {

            if (!(sprite->flags & 0x40) &&
                sprite->frameTable == garuda_walk_direction_frames) {
                bob_phase = (body->tail.scratch.garuda.bob_phase);
                (body->tail.scratch.garuda.bob_phase) = bob_phase + 1;
                (body->unk_A4.value) += rsin((s16)bob_phase * 0xAA) << 5;
            }
            if (!((body->action_state_flags) & 8)) {
                floor_delta = sample_terrain_surface_height((u16)motion->x.w.i,
                    (u16)motion->y.w.i,
                            state->ground_height - 0x20) -
                        state->ground_height;
                height_offset = (body->height_offset.parts.high);
                if (height_offset > floor_delta - 0x18) {
                    (body->height_offset.parts.high) =
                        (body->height_offset.parts.high) - 8;
                } else if (height_offset < floor_delta - 0x20) {
                    (body->height_offset.parts.high) =
                        (body->height_offset.parts.high) + 8;
                }
            }
        }
    } else {
        if (part_flags & SPRITE_ANIM_PAUSED) {
            sprite->flags = part_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            sprite->flags = part_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        state_mask_b = 0xF7FFFFFF;
        mode_or_dir = (state->flags1C &= state_mask_b);
        if (!(mode_or_dir & 0x40000)) {
            bob_offset = (body->unk_A4.value);
            (body->tail.scratch.garuda.bob_phase) = 0;
            (body->unk_A4.value) = 0;
            (body->height_offset.value) -= bob_offset;
            if (!((body->action_state_flags) & 8)) {
                floor_delta = sample_terrain_surface_height((u16)motion->x.w.i,
                    (u16)motion->y.w.i,
                            state->ground_height - 0x20) -
                        state->ground_height;
                if (floor_delta < (body->height_offset.parts.high)) {
                    (body->height_offset.parts.high) = floor_delta;
                    (body->fall_ticks) = 0;
                    motion->velocity_z.v = 0;
                    state->flags1C |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & 0x40) &&
                sprite->frameTable == garuda_walk_direction_frames) {
                u16 wave_phase;
                wave_phase = (body->tail.scratch.garuda.bob_phase);
                (body->tail.scratch.garuda.bob_phase) = wave_phase + 1;
                (body->unk_A4.value) += rsin((s16)wave_phase * 0xAA) << 5;
            }
            if (!((body->action_state_flags) & 8)) {
                floor_delta = sample_terrain_surface_height((u16)motion->x.w.i,
                    (u16)motion->y.w.i,
                            state->ground_height - 0x20) -
                        state->ground_height;
                height_offset = (body->height_offset.parts.high);
                if (height_offset > floor_delta - 0x18) {
                    (body->height_offset.parts.high) =
                        (body->height_offset.parts.high) - 8;
                } else if (height_offset < floor_delta - 0x20) {
                    (body->height_offset.parts.high) =
                        (body->height_offset.parts.high) + 8;
                }
            }
        }

    }
    if (state->flags1C & ACTOR_REFRESH_GROUND) {
        state->flags1C &= ACTOR_REFRESH_GROUND_CLEAR_MASK;
        floor_delta = sample_terrain_surface_height((sprite->tile_x << 6) | 0x20,
            (sprite->tile_y << 6) | 0x20,
            state->ground_height - 0x20);
        if ((s16)floor_delta < 0x200) {
            (body->height_offset.parts.high) += state->ground_height - floor_delta;
            state->ground_height = floor_delta;
        }
    }
    motion->z.w.i = state->ground_height +
        (body->height_offset.parts.high)
            - (body->unk_A4.halves.high);
    sprite->flags |= 0x40;
}
