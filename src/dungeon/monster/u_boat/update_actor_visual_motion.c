#include "dungeon/monster/u_boat_frames.h"
#include "common.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/level.h"



#include "dungeon/monster/u_boat.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"
#include "engine/texture.h"
#include "sdk/libgte.h"
#include "slus.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "shared/actor_status_flags.h"


/* Update object callbacks, motion, facing, and ground-relative height. */
/* Runs U-Boat's callbacks, facing, and motion, adds idle bobbing, and resolves falling and
 * terrain-relative height. */
void update_actor_visual_motion(ActorRecord *body, ObjectPosition *motion_arg, SpriteFrameState *sprite)
{
    ActorRecord *base = body;
    s16 state_or_dir;
    s32 direction;
    s32 prior_state;
    s32 update_value_2;
    void *check_obj;
    void *check_motion;
    void *check_part;
    void *check_context;
    u16 part_flags;
    ActorActionHandler paused_callback;
    ActorActionHandler callback;
    s32 new_state;
    s16 ground_height;
    s32 flags;
    s32 normal_flags;
    s32 special_flags;
    u16 new_part_flags;
    u16 bob_step;
    s32 bob_phase;

    if (g_dungeon_status.flags & 0x2000) {
        paused_callback = body->unk_8C.handler;
        if (paused_callback == update_actor_turn_and_action) {
            void *callback_obj = body;

            paused_callback(callback_obj, motion_arg, sprite, callback_obj);
            return;
        }
        body->movement_queue_state &= 0x7F;
        return;
    }

    check_obj = body;
    check_motion = motion_arg;
    check_part = sprite;
    update_value_2 = ((u8)body->pending_turn_updates);
    check_context = body;
    state_or_dir = (s8)update_value_2;
    if (refresh_actor_facing_and_lifecycle(check_obj, check_motion, check_part, check_context) != 0) {
        return;
    }

    callback = body->unk_8C.handler;
    if (callback != 0) {
        callback(body, motion_arg, sprite, body);
    }
    uboat_callbacks[body->action_id](body, motion_arg, sprite, body);

    prior_state = (s32)state_or_dir << 16;
    new_state = body->pending_turn_updates;
    prior_state >>= 16;
    if (prior_state != new_state) {
        try_move_actor_to_valid_position(body, motion_arg, sprite, body);
    }

    motion_arg->x.v += motion_arg->velocity_x.v;
    motion_arg->y.v += motion_arg->velocity_y.v;

    if (!((body->flags1C) & 0x40000) &&
        !(body->action_state_flags & 8)) {
        motion_arg->velocity_z.v += (body->fall_ticks) * 0x14000;
        body->fall_ticks++;
    } else {
        body->fall_ticks = 0;
    }
    body->height_offset.value += motion_arg->velocity_z.v;
    part_flags = sprite->flags;

    if (!(part_flags & SPRITE_OFFSCREEN)) {
        u16 facing_flags;

        direction = VIEW_DIRECTION(base->facing);
        state_or_dir = direction;
        if (body->sprite_direction != state_or_dir) {
            u8 *facing_frames = sprite->frameTable;
            select_indirect_table_entry(sprite,
                facing_frames[state_or_dir],
                sprite->frame_index);
            body->sprite_direction = direction;
        }

        if (dir_sprite_flag[state_or_dir] != 0) {
            facing_flags = sprite->flags;
            facing_flags |= SPRITE_FLIP_X;
        } else {
            facing_flags = sprite->flags & ~SPRITE_FLIP_X;
        }
        sprite->flags = facing_flags;

        apply_monster_koyaw_data((base->flags1C), &sprite->color.c.r);
        if (!((base->flags1C) & ACTOR_PARALYZED)) {
            if (!(sprite->flags & 0x40)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            base->flags1C &= 0xFFFBFFFF;
        }

        normal_flags = (base->flags1C) & ACTOR_GROUNDED_CLEAR_MASK;
        base->flags1C = normal_flags;
        if (normal_flags & 0x40000) {
            if (!(sprite->flags & 0x40) &&
                sprite->frameTable == uboat_default_frames) {
                s32 bob_signed;

                bob_step = body->unk_9E++;
                bob_signed = (s32)bob_step << 16;
                bob_signed >>= 16;
                bob_phase = bob_signed * 0x55;
                body->unk_A0.value +=
                    rsin(bob_phase) << 4;
            }

            ground_height = -0x20;
            if (!(body->action_state_flags & 8)) {
                if (ground_height < body->height_offset.parts.high) {
                    body->height_offset.parts.high = body->height_offset.parts.high - 8;
                } else {
                    if (body->height_offset.parts.high < -0x28) {
                        body->height_offset.parts.high = body->height_offset.parts.high + 8;
                    }
                }
            }
        } else {
            s32 bob_offset = body->unk_A0.value;
            body->unk_9E = 0;
            body->unk_A0.value = 0;
            body->height_offset.value -= bob_offset;
            if (!(body->action_state_flags & 8)) {
                ground_height = sample_terrain_surface_height(((u16) motion_arg->x.w.i),
                                      ((u16) motion_arg->y.w.i),
                                      base->ground_height - 0x20) -
                        base->ground_height;
                if (ground_height < body->height_offset.parts.high) {
                    body->height_offset.parts.high = ground_height;
                    body->fall_ticks = 0;
                    motion_arg->velocity_z.v = 0;
                    base->flags1C |= ACTOR_GROUNDED;
                }
            }
        }
    } else {
        new_part_flags = part_flags & SPRITE_ANIM_PAUSED;
        if (new_part_flags) {
            sprite->flags = part_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            sprite->flags = part_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }

        special_flags = (base->flags1C) & ACTOR_GROUNDED_CLEAR_MASK;
        base->flags1C = special_flags;
        if (!(special_flags & 0x40000)) {
            s32 bob_offset = body->unk_A0.value;
            body->unk_9E = 0;
            body->unk_A0.value = 0;
            body->height_offset.value -= bob_offset;
            if (!(body->action_state_flags & 8)) {
                ground_height = sample_terrain_surface_height(((u16) motion_arg->x.w.i),
                                      ((u16) motion_arg->y.w.i),
                                      base->ground_height - 0x20) -
                        base->ground_height;
                if (ground_height < body->height_offset.parts.high) {
                    body->height_offset.parts.high = ground_height;
                    body->fall_ticks = 0;
                    motion_arg->velocity_z.v = 0;
                    base->flags1C |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & 0x40) &&
                sprite->frameTable == uboat_default_frames) {
                s32 bob_signed;

                bob_step = body->unk_9E++;
                bob_signed = (s32)bob_step << 16;
                bob_signed >>= 16;
                bob_phase = bob_signed * 0x55;
                body->unk_A0.value +=
                    rsin(bob_phase) << 4;
            }

            ground_height = -0x20;
            if (!(body->action_state_flags & 8)) {
                if (ground_height < body->height_offset.parts.high) {
                    body->height_offset.parts.high = body->height_offset.parts.high - 8;
                } else if (body->height_offset.parts.high < -0x28) {
                    body->height_offset.parts.high = body->height_offset.parts.high + 8;
                }
            }
        }

        if (body->tail.scratch.u_boat.aura_active != 0) {
            body->height_offset.parts.high = 0;
        }
    }

    flags = (base->flags1C);
    if (flags & ACTOR_REFRESH_GROUND) {
        base->flags1C = flags & ACTOR_REFRESH_GROUND_CLEAR_MASK;
        ground_height = sample_terrain_surface_height(
            (sprite->tile_x << 6) | 0x20,
            (sprite->tile_y << 6) | 0x20,
            base->ground_height - 0x20);
        if (ground_height < 0x200) {
            body->height_offset.parts.high += base->ground_height - ground_height;
            base->ground_height = ground_height;
        }
    }

    motion_arg->z.w.i = base->ground_height +
        body->height_offset.parts.high - body->unk_A0.parts.high;
    sprite->flags |= 0x40;
}
