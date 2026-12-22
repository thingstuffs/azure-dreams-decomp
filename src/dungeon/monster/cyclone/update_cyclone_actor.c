#include "slus.h"
#include "common.h"
#include "dungeon/monster/cyclone.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "engine/texture.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "sdk/libgte.h"
#include "dungeon/monster/cyclone_frames.h"


struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "shared/actor_status_flags.h"

/* Updates actor direction, callbacks, motion, and ground height. */
/* Runs Cyclone's callbacks, updates table-dependent sprite mirroring and idle bobbing, and resolves ground
 * contact. */
void update_cyclone_actor(ActorRecord *input_actor, ObjectPosition *input_motion, SpriteFrameState *input_entity)
{
    ActorRecord *subject = input_actor;
    s16 direction;
    s16 direction_index;
    s16 old_type;
    s32 height_offset;
    s32 height_adjust;
    ActorActionHandler special_callback;
    ActorActionHandler dispatch_callback;
    u16 entity_flags;
    s32 actor_flags;
    s16 ground;
    s32 correction;

    if (g_dungeon_status.flags & 0x2000) {
        special_callback = input_actor->unk_8C.handler;
        if (special_callback == dispatch_cyclone_actions) {
            special_callback((input_actor), input_motion, input_entity, (input_actor));
            return;
        }
        input_actor->movement_queue_state &= 0x7F;
        return;
    }

    old_type = input_actor->pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(input_actor, input_motion, input_entity, input_actor) != 0) {
        return;
    }

    entity_flags = input_entity->flags;
    if (!(entity_flags & 0x8000)) {
        u16 updated_flags;

        direction = VIEW_DIRECTION(input_actor->facing);
        direction_index = direction;

        if (input_actor->sprite_direction != direction) {
            if (input_entity->frameTable != 0) {
                u8 *facing_frames = input_entity->frameTable;
                select_indirect_table_entry(input_entity, facing_frames[direction], input_entity->frame_index);
            }
            input_actor->sprite_direction = direction;
        }

        if (input_entity->frameTable == cyclone_fade_direction_frames && dir_sprite_flag[direction_index] != 0) {
            updated_flags = input_entity->flags | SPRITE_FLIP_X;
        } else {
            updated_flags = input_entity->flags & ~SPRITE_FLIP_X;
        }
        input_entity->flags = updated_flags;
        apply_monster_koyaw_data(subject->flags1C, &input_entity->color.c.r);
        if (!(subject->flags1C & ACTOR_PARALYZED)) {
            if (!(input_entity->flags & 0x40)) {
                advance_sprite_animation_and_textures(input_entity);
            }
        } else {
            input_entity->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            subject->flags1C &= 0xFFFBFFFF;
        }
    } else {
        if (entity_flags & 0x0800) {
            input_entity->flags = entity_flags & 0x8FFF;
        } else {
            input_entity->flags = entity_flags | 0x7000;
        }
    }

    dispatch_callback = input_actor->unk_8C.handler;
    if (dispatch_callback != 0) {
        dispatch_callback(input_actor, input_motion, input_entity, subject);
    }
    cyclone_callbacks[input_actor->action_id](input_actor, input_motion, input_entity, subject);

    if (old_type != subject->pending_turn_updates) {
        try_move_actor_to_valid_position(input_actor, input_motion, input_entity, subject);
    }

    input_motion->x.v += input_motion->velocity_x.v;
    input_motion->y.v += input_motion->velocity_y.v;

    if (!(subject->flags1C & 0x00040000) && !(input_actor->action_state_flags & 8)) {
        input_motion->velocity_z.v += input_actor->fall_ticks * 0x14000;
        input_actor->fall_ticks++;
    } else {
        input_actor->fall_ticks = 0;
    }
    input_actor->height_offset.value += input_motion->velocity_z.v;

    if (!(input_entity->flags & SPRITE_OFFSCREEN)) {
        actor_flags = subject->flags1C;
        actor_flags &= ACTOR_GROUNDED_CLEAR_MASK;
        subject->flags1C = actor_flags;
        actor_flags &= 0x00040000;
        if (actor_flags) {
            if (!(input_entity->flags & 0x40) && input_entity->frameTable == cyclone_move_direction_frames) {
                u16 correction_count = input_actor->tail.scratch.cyclone.correction_count;
                input_actor->tail.scratch.cyclone.correction_count = correction_count + 1;
                input_actor->unk_A4.value += rsin((s16)correction_count * 0xAA) << 5;
            }
            if (!(input_actor->action_state_flags & 8)) {
                height_adjust = -0x18;
                height_offset = input_actor->height_offset.parts.high;
                entity_flags = input_actor->height_offset.parts.high;
                if (height_adjust < height_offset) {
                    height_adjust = entity_flags - 8;
                    input_actor->height_offset.parts.high = height_adjust;
                } else {
                    height_adjust = height_offset < -0x20;
                    if (height_adjust) {
                        height_adjust = entity_flags + 8;
                        input_actor->height_offset.parts.high = height_adjust;
                    }
                }
            }
        } else {
            s32 reset_correction;

            reset_correction = input_actor->unk_A4.value;
            input_actor->tail.scratch.cyclone.correction_count = 0;
            input_actor->unk_A4.value = 0;
            input_actor->height_offset.value -= reset_correction;
            if (!(input_actor->action_state_flags & 8)) {
                ground = (s16)(sample_terrain_surface_height(
                    (u16)input_motion->x.w.i,
                    (u16)input_motion->y.w.i,
                    subject->ground_height - 0x20) - subject->ground_height);
                if (ground < input_actor->height_offset.parts.high) {
                    input_actor->height_offset.parts.high = ground;
                    input_actor->fall_ticks = 0;
                    input_motion->velocity_z.v = 0;
                    subject->flags1C |= ACTOR_GROUNDED;
                }
            }
        }
    } else {
        actor_flags = subject->flags1C;
        actor_flags &= ACTOR_GROUNDED_CLEAR_MASK;
        subject->flags1C = actor_flags;
        actor_flags &= 0x00040000;
        if (!actor_flags) {
            correction = input_actor->unk_A4.value;
            input_actor->tail.scratch.cyclone.correction_count = 0;
            input_actor->unk_A4.value = 0;
            input_actor->height_offset.value -= correction;
            if (!(input_actor->action_state_flags & 8)) {
                ground = (s16)(sample_terrain_surface_height(
                    (u16)input_motion->x.w.i,
                    (u16)input_motion->y.w.i,
                    subject->ground_height - 0x20) - subject->ground_height);
                if (ground < input_actor->height_offset.parts.high) {
                    input_actor->height_offset.parts.high = ground;
                    input_actor->fall_ticks = 0;
                    input_motion->velocity_z.v = 0;
                    subject->flags1C |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(input_entity->flags & 0x40) && input_entity->frameTable == cyclone_move_direction_frames) {
                u16 correction_count = input_actor->tail.scratch.cyclone.correction_count;
                input_actor->tail.scratch.cyclone.correction_count = correction_count + 1;
                input_actor->unk_A4.value += rsin((s16)correction_count * 0xAA) << 5;
            }
            if (!(input_actor->action_state_flags & 8)) {
                height_adjust = -0x18;
                height_offset = input_actor->height_offset.parts.high;
                entity_flags = input_actor->height_offset.parts.high;
                if (height_adjust < height_offset) {
                    height_adjust = entity_flags - 8;
                    input_actor->height_offset.parts.high = height_adjust;
                } else {
                    height_adjust = height_offset < -0x20;
                    if (height_adjust) {
                        height_adjust = entity_flags + 8;
                        input_actor->height_offset.parts.high = height_adjust;
                    }
                }
            }
        }
    }

    actor_flags = subject->flags1C;
    if (actor_flags & ACTOR_REFRESH_GROUND) {
        subject->flags1C = actor_flags & ACTOR_REFRESH_GROUND_CLEAR_MASK;
        ground = sample_terrain_surface_height((input_entity->tile_x << 6) | 0x20,
                               (input_entity->tile_y << 6) | 0x20,
                               subject->ground_height - 0x20);
        if (ground < 0x200) {
            input_actor->height_offset.parts.high += subject->ground_height - ground;
            subject->ground_height = ground;
        }
    }

    input_motion->z.w.i = subject->ground_height +
                       input_actor->height_offset.parts.high -
                       input_actor->unk_A4.halves.high;
    input_entity->flags |= 0x40;

    return;
}
