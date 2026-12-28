#include "slus.h"
#include "common.h"
#include "shared/entity.h"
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
#include "dungeon/level/movement_limits.h"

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
    u16 direction;
    u32 value_bits;
    u32 state_mask_b;
    ActorActionHandler callback;
    s32 height_offset;
    s16 floor_delta;
    u16 part_flags;
    s16 bob_phase;
    s32 bob_offset;
    u8 direction_flag;
    s16 saved_mode;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        callback = body->action_callback.handler;
        if (callback == dispatch_garuda_actions) {
            void *entry_obj = body;
            callback(entry_obj, motion, sprite, entry_obj);
            return;
        } else {
            body->creature.movement_queue_state &= PATH_LENGTH_MASK;
            return;
        }
    }

    saved_mode = body->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(body, motion, sprite, body) != 0) {
        return;
    }

    update_callback = body->action_callback.handler;
    if (update_callback != 0) {
        update_callback(body, motion, sprite, body);
    }
    garuda_callbacks[body->action_id](body, motion, sprite, body);
    if (saved_mode != body->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(body, motion, sprite, body);
    }

    old_x = motion->x.v;
    velocity_x = motion->velocity_x.v;
    old_y = motion->y.v;
    velocity_y = motion->velocity_y.v;
    motion->x.v = old_x + velocity_x;
    motion->y.v = old_y + velocity_y;

    if (!(body->creature.state_flags & ACTOR_HOVERING) &&
        !(body->action_state_flags & ACTION_NO_GRAVITY)) {
        motion->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks += 1;
    } else {
        body->fall_ticks = 0;
    }

    body->height_offset.value += motion->velocity_z.v;
    part_flags = sprite->flags;
    if (!(part_flags & SPRITE_OFFSCREEN)) {
        value_bits = g_game_work.view.camera_rotation.parts.viewAngle +
            state->creature.facing + ANGLE_STEP / 2;
        direction = ((s32)value_bits >> DIRECTION_SHIFT) & DIRECTION_MASK;
        mode_or_dir = direction;
        mode_or_dir = (s16)mode_or_dir;
        if (body->sprite_direction != mode_or_dir) {
            u8 *facing_frames = sprite->frameTable;
            set_sprite_group_frame(sprite,
                facing_frames[mode_or_dir],
                sprite->frame_index);
            body->sprite_direction = direction;
        }
        direction_flag = dir_sprite_flag[mode_or_dir];
        if (direction_flag != 0) {
            value_bits = sprite->flags | SPRITE_FLIP_X;
        } else {
            value_bits = sprite->flags & ~SPRITE_FLIP_X;
        }

        sprite->flags = value_bits;

        apply_actor_status_tint(state->creature.state_flags, &sprite->color);
        if (!(state->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            state->creature.state_flags &= ~ACTOR_HOVERING;
        }
        mode_or_dir = state->creature.state_flags &= ~ACTOR_GROUNDED;
        if (!(mode_or_dir & ACTOR_HOVERING)) {
            s16 landing_delta;
            s32 landing_offset;
            landing_offset = body->action_data.height;
            body->tail.scratch.garuda.bob_phase = 0;
            body->action_data.height = 0;
            body->height_offset.value -= landing_offset;
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                landing_delta = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                            state->creature.ground_height - HEIGHT_STEP) -
                        state->creature.ground_height;
                if (landing_delta < body->height_offset.parts.high) {
                    body->height_offset.parts.high = landing_delta;
                    body->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    state->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {

            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
                sprite->frameTable == garuda_walk_direction_frames) {
                bob_phase = body->tail.scratch.garuda.bob_phase++;
                body->action_data.height += rsin(bob_phase * 0xAA) << 5;
            }
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                floor_delta = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                            state->creature.ground_height - HEIGHT_STEP) -
                        state->creature.ground_height;
                height_offset = body->height_offset.parts.high;
                if (height_offset > floor_delta - 0x18) {
                    body->height_offset.parts.high -= HOVER_STEP;
                } else if (height_offset < floor_delta - 0x20) {
                    body->height_offset.parts.high += HOVER_STEP;
                }
            }
        }
    } else {
        if (part_flags & SPRITE_ANIM_PAUSED) {
            sprite->flags = part_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            sprite->flags = part_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        state_mask_b = ~ACTOR_GROUNDED;
        mode_or_dir = (state->creature.state_flags &= state_mask_b);
        if (!(mode_or_dir & ACTOR_HOVERING)) {
            bob_offset = body->action_data.height;
            body->tail.scratch.garuda.bob_phase = 0;
            body->action_data.height = 0;
            body->height_offset.value -= bob_offset;
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                floor_delta = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                            state->creature.ground_height - HEIGHT_STEP) -
                        state->creature.ground_height;
                if (floor_delta < body->height_offset.parts.high) {
                    body->height_offset.parts.high = floor_delta;
                    body->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    state->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
                sprite->frameTable == garuda_walk_direction_frames) {
                s16 wave_phase;
                wave_phase = body->tail.scratch.garuda.bob_phase++;
                body->action_data.height += rsin(wave_phase * 0xAA) << 5;
            }
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                floor_delta = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                            state->creature.ground_height - HEIGHT_STEP) -
                        state->creature.ground_height;
                height_offset = body->height_offset.parts.high;
                if (height_offset > floor_delta - 0x18) {
                    body->height_offset.parts.high -= HOVER_STEP;
                } else if (height_offset < floor_delta - 0x20) {
                    body->height_offset.parts.high += HOVER_STEP;
                }
            }
        }

    }
    if (state->creature.state_flags & ACTOR_REFRESH_GROUND) {
        state->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
        floor_delta = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
            state->creature.ground_height - HEIGHT_STEP);
        if (floor_delta < TERRAIN_NO_FLOOR) {
            body->height_offset.parts.high += state->creature.ground_height - floor_delta;
            state->creature.ground_height = floor_delta;
        }
    }
    motion->z.w.i = state->creature.ground_height +
        body->height_offset.parts.high
            - body->action_data.halves.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
