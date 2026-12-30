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

/* Only movement frames add to the bob. Gravity controls the separate height correction. */
#define UPDATE_CYCLONE_HOVER(actor, sprite) {                                        \
    if (!((sprite)->flags & SPRITE_UPDATED_THIS_FRAME) &&                            \
        (sprite)->frameTable == cyclone_move_direction_frames) {                     \
        s16 bob_tick = (actor)->tail.scratch.cyclone.correction_count++;             \
        (actor)->action_data.height += rsin(bob_tick * 0xAA) << 5;                   \
    }                                                                                \
    if (!((actor)->action_state_flags & ACTION_NO_GRAVITY)) {                        \
        s32 height_adjust = -24;                                                   \
        s32 height_offset = (actor)->height_offset.parts.high;                       \
        u16 height_bits = (actor)->height_offset.parts.high;                         \
        if (height_adjust < height_offset) {                                         \
            height_adjust = height_bits - HOVER_STEP;                                \
            (actor)->height_offset.parts.high = height_adjust;                       \
        } else {                                                                     \
            height_adjust = height_offset < -32;                                   \
            if (height_adjust) {                                                     \
                height_adjust = height_bits + HOVER_STEP;                            \
                (actor)->height_offset.parts.high = height_adjust;                   \
            }                                                                        \
        }                                                                            \
    }                                                                                \
}

/* Runs Cyclone's callbacks, updates table-dependent sprite mirroring and idle bobbing, and resolves ground
 * contact. */
void update_cyclone_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *subject = body;
    s16 direction;
    s16 previous_turn_updates;
    ActorActionHandler special_callback;
    ActorActionHandler dispatch_callback;
    u16 sprite_flags;
    s32 actor_flags;
    s16 ground_offset;
    s16 ground_height;
    s32 correction;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        special_callback = body->action_callback.handler;
        if (special_callback == update_cyclone_turn) {
            special_callback((body), position, sprite, (body));
            return;
        }
        body->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    previous_turn_updates = body->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(body, position, sprite, body) != 0) {
        return;
    }

    sprite_flags = sprite->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        u16 updated_flags;

        direction = VIEW_DIRECTION(body->creature.facing);

        if (body->sprite_direction != direction) {
            if (sprite->frameTable != NULL) {
                u8 *facing_frames = sprite->frameTable;
                set_sprite_group_frame(sprite, facing_frames[direction], sprite->frame_index);
            }
            body->sprite_direction = direction;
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
        if (sprite_flags & SPRITE_ANIM_PAUSED) {
            sprite->flags = sprite_flags & ~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        } else {
            sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
    }

    dispatch_callback = body->action_callback.handler;
    if (dispatch_callback != NULL) {
        dispatch_callback(body, position, sprite, subject);
    }
    cyclone_callbacks[body->action_id](body, position, sprite, subject);

    if (previous_turn_updates != subject->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(body, position, sprite, subject);
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    if (!(subject->creature.state_flags & ACTOR_HOVERING) && !(body->action_state_flags & ACTION_NO_GRAVITY)) {
        position->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks++;
    } else {
        body->fall_ticks = 0;
    }
    body->height_offset.value += position->velocity_z.v;

    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        actor_flags = subject->creature.state_flags;
        actor_flags &= ~ACTOR_GROUNDED;
        subject->creature.state_flags = actor_flags;
        actor_flags &= ACTOR_HOVERING;
        if (actor_flags) {
            UPDATE_CYCLONE_HOVER(body, sprite);
        } else {
            s32 reset_correction;

            reset_correction = body->action_data.height;
            body->tail.scratch.cyclone.correction_count = 0;
            body->action_data.height = 0;
            body->height_offset.value -= reset_correction;
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_offset = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                              subject->creature.ground_height - HEIGHT_STEP) -
                                subject->creature.ground_height;
                if (ground_offset < body->height_offset.parts.high) {
                    body->height_offset.parts.high = ground_offset;
                    body->fall_ticks = 0;
                    position->velocity_z.v = 0;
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
            correction = body->action_data.height;
            body->tail.scratch.cyclone.correction_count = 0;
            body->action_data.height = 0;
            body->height_offset.value -= correction;
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_offset = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                              subject->creature.ground_height - HEIGHT_STEP) -
                                subject->creature.ground_height;
                if (ground_offset < body->height_offset.parts.high) {
                    body->height_offset.parts.high = ground_offset;
                    body->fall_ticks = 0;
                    position->velocity_z.v = 0;
                    subject->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            UPDATE_CYCLONE_HOVER(body, sprite);
        }
    }

    actor_flags = subject->creature.state_flags;
    if (actor_flags & ACTOR_REFRESH_GROUND) {
        subject->creature.state_flags = actor_flags & ~ACTOR_REFRESH_GROUND;
        ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                      subject->creature.ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            body->height_offset.parts.high += subject->creature.ground_height - ground_height;
            subject->creature.ground_height = ground_height;
        }
    }

    position->z.w.i = subject->creature.ground_height +
                      body->height_offset.parts.high -
                      body->action_data.halves.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
