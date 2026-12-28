#include "slus.h"
#include "common.h"
#include "shared/entity.h"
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
#include "dungeon/level/movement_limits.h"

/* Updates actor direction, callbacks, motion, and ground height. */
/* Runs Cyclone's callbacks, updates table-dependent sprite mirroring and idle bobbing, and resolves ground
 * contact. */
void update_cyclone_actor(ActorRecord *input_actor, ObjectPosition *input_motion, SpriteFrameState *sprite)
{
    ActorRecord *subject = input_actor;
    s16 direction;
    s16 old_type;
    s32 height_offset;
    s32 height_adjust;
    ActorActionHandler special_callback;
    ActorActionHandler dispatch_callback;
    u16 entity_flags;
    s32 actor_flags;
    s16 ground;
    s32 correction;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        special_callback = input_actor->action_callback.handler;
        if (special_callback == dispatch_cyclone_actions) {
            special_callback((input_actor), input_motion, sprite, (input_actor));
            return;
        }
        input_actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    old_type = input_actor->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(input_actor, input_motion, sprite, input_actor) != 0) {
        return;
    }

    entity_flags = sprite->flags;
    if (!(entity_flags & SPRITE_OFFSCREEN)) {
        u16 updated_flags;

        direction = VIEW_DIRECTION(input_actor->creature.facing);

        if (input_actor->sprite_direction != direction) {
            if (sprite->frameTable != 0) {
                u8 *facing_frames = sprite->frameTable;
                set_sprite_group_frame(sprite, facing_frames[direction], sprite->frame_index);
            }
            input_actor->sprite_direction = direction;
        }

        if (sprite->frameTable == cyclone_fade_direction_frames && dir_sprite_flag[direction] != 0) {
            updated_flags = sprite->flags | SPRITE_FLIP_X;
        } else {
            updated_flags = sprite->flags & ~SPRITE_FLIP_X;
        }
        sprite->flags = updated_flags;
        apply_actor_status_tint(subject->creature.state_flags, &sprite->color);
        if (!(subject->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            subject->creature.state_flags &= ~ACTOR_HOVERING;
        }
    } else {
        if (entity_flags & SPRITE_ANIM_PAUSED) {
            sprite->flags = entity_flags & ~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        } else {
            sprite->flags = entity_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
    }

    dispatch_callback = input_actor->action_callback.handler;
    if (dispatch_callback != 0) {
        dispatch_callback(input_actor, input_motion, sprite, subject);
    }
    cyclone_callbacks[input_actor->action_id](input_actor, input_motion, sprite, subject);

    if (old_type != subject->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(input_actor, input_motion, sprite, subject);
    }

    input_motion->x.v += input_motion->velocity_x.v;
    input_motion->y.v += input_motion->velocity_y.v;

    if (!(subject->creature.state_flags & ACTOR_HOVERING) && !(input_actor->action_state_flags & ACTION_NO_GRAVITY)) {
        input_motion->velocity_z.v += input_actor->fall_ticks * FALL_SPEED_PER_TICK;
        input_actor->fall_ticks++;
    } else {
        input_actor->fall_ticks = 0;
    }
    input_actor->height_offset.value += input_motion->velocity_z.v;

    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        actor_flags = subject->creature.state_flags;
        actor_flags &= ~ACTOR_GROUNDED;
        subject->creature.state_flags = actor_flags;
        actor_flags &= ACTOR_HOVERING;
        if (actor_flags) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) && sprite->frameTable == cyclone_move_direction_frames) {
                u16 correction_count = input_actor->tail.scratch.cyclone.correction_count++;
                input_actor->action_data.height += rsin((s16)correction_count * 0xAA) << 5;
            }
            if (!(input_actor->action_state_flags & ACTION_NO_GRAVITY)) {
                height_adjust = -0x18;
                height_offset = input_actor->height_offset.parts.high;
                entity_flags = input_actor->height_offset.parts.high;
                if (height_adjust < height_offset) {
                    height_adjust = entity_flags - HOVER_STEP;
                    input_actor->height_offset.parts.high = height_adjust;
                } else {
                    height_adjust = height_offset < -0x20;
                    if (height_adjust) {
                        height_adjust = entity_flags + HOVER_STEP;
                        input_actor->height_offset.parts.high = height_adjust;
                    }
                }
            }
        } else {
            s32 reset_correction;

            reset_correction = input_actor->action_data.height;
            input_actor->tail.scratch.cyclone.correction_count = 0;
            input_actor->action_data.height = 0;
            input_actor->height_offset.value -= reset_correction;
            if (!(input_actor->action_state_flags & ACTION_NO_GRAVITY)) {
                ground = sample_terrain_surface_height(input_motion->x.w.i, input_motion->y.w.i,
                    subject->creature.ground_height - HEIGHT_STEP) - subject->creature.ground_height;
                if (ground < input_actor->height_offset.parts.high) {
                    input_actor->height_offset.parts.high = ground;
                    input_actor->fall_ticks = 0;
                    input_motion->velocity_z.v = 0;
                    subject->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        }
    } else {
        actor_flags = subject->creature.state_flags;
        actor_flags &= ~ACTOR_GROUNDED;
        subject->creature.state_flags = actor_flags;
        actor_flags &= ACTOR_HOVERING;
        if (!actor_flags) {
            correction = input_actor->action_data.height;
            input_actor->tail.scratch.cyclone.correction_count = 0;
            input_actor->action_data.height = 0;
            input_actor->height_offset.value -= correction;
            if (!(input_actor->action_state_flags & ACTION_NO_GRAVITY)) {
                ground = sample_terrain_surface_height(input_motion->x.w.i, input_motion->y.w.i,
                    subject->creature.ground_height - HEIGHT_STEP) - subject->creature.ground_height;
                if (ground < input_actor->height_offset.parts.high) {
                    input_actor->height_offset.parts.high = ground;
                    input_actor->fall_ticks = 0;
                    input_motion->velocity_z.v = 0;
                    subject->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) && sprite->frameTable == cyclone_move_direction_frames) {
                u16 correction_count = input_actor->tail.scratch.cyclone.correction_count++;
                input_actor->action_data.height += rsin((s16)correction_count * 0xAA) << 5;
            }
            if (!(input_actor->action_state_flags & ACTION_NO_GRAVITY)) {
                height_adjust = -0x18;
                height_offset = input_actor->height_offset.parts.high;
                entity_flags = input_actor->height_offset.parts.high;
                if (height_adjust < height_offset) {
                    height_adjust = entity_flags - HOVER_STEP;
                    input_actor->height_offset.parts.high = height_adjust;
                } else {
                    height_adjust = height_offset < -0x20;
                    if (height_adjust) {
                        height_adjust = entity_flags + HOVER_STEP;
                        input_actor->height_offset.parts.high = height_adjust;
                    }
                }
            }
        }
    }

    actor_flags = subject->creature.state_flags;
    if (actor_flags & ACTOR_REFRESH_GROUND) {
        subject->creature.state_flags = actor_flags & ~ACTOR_REFRESH_GROUND;
        ground = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                               subject->creature.ground_height - HEIGHT_STEP);
        if (ground < TERRAIN_NO_FLOOR) {
            input_actor->height_offset.parts.high += subject->creature.ground_height - ground;
            subject->creature.ground_height = ground;
        }
    }

    input_motion->z.w.i = subject->creature.ground_height +
                       input_actor->height_offset.parts.high -
                       input_actor->action_data.halves.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;

}
