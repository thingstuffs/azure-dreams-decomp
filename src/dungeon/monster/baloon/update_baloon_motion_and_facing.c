#include "slus.h"
#include "dungeon/monster/baloon_frames.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/direction.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "engine/texture.h"
#include "dungeon/actor.h"
#include "sdk/libgte.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"

#include "dungeon/monster/baloon.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"

/* Runs Baloon's callbacks, facing, and motion, adds its idle bob, and uses a separate height rule for
 * BALOON_STATE_CARRY_UP. */
void update_baloon_motion_and_facing(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 previous_turn_updates;
    ActorRecord *actor_alias = actor;
    ActorActionHandler first_callback;
    ActorActionHandler dispatch_callback;
    s32 actor_flags;
    s32 bob_offset;
    s16 ground_delta;
    s16 ground_height;
    s32 hover_limit;
    s32 above_band;
    s32 next_offset;
    s32 height;
    u16 sprite_flags_or_hover_offset;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        first_callback = actor->action_callback.handler;
        if (first_callback == update_baloon_turn) {
            ActorRecord *callback_actor = actor;

            first_callback(callback_actor, position, sprite, callback_actor);
            return;
        }
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    previous_turn_updates = actor->creature.pending_turn_updates;

    if (refresh_actor_facing_and_lifecycle(actor, position, sprite, actor) != 0) {
        return;
    }
    dispatch_callback = actor->action_callback.handler;
    if (dispatch_callback != NULL) {
        dispatch_callback(actor, position, sprite, actor);
    }
    baloon_callbacks[actor->action_id](actor, position, sprite, actor);
    if (previous_turn_updates != actor->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(actor, position, sprite, actor);
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    if (!(actor->creature.state_flags & ACTOR_HOVERING) &&
        !(actor->action_state_flags & ACTION_NO_GRAVITY)) {
        position->velocity_z.v += actor->fall_ticks * FALL_SPEED_PER_TICK;
        actor->fall_ticks++;
    } else {
        actor->fall_ticks = 0;
    }

    actor->height_offset.value += position->velocity_z.v;
    sprite_flags_or_hover_offset = sprite->flags;

    if (!(sprite_flags_or_hover_offset & SPRITE_OFFSCREEN)) {
        s16 direction = VIEW_DIRECTION(actor_alias->creature.facing);

        if (actor->sprite_direction != direction) {
            u8 *facing_frames = sprite->frameTable;

            set_sprite_group_frame(sprite, facing_frames[direction], sprite->frame_index);
            actor->sprite_direction = direction;
        }
        if (dir_sprite_flag[direction] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        apply_actor_status_tint(actor_alias->creature.state_flags, &sprite->color);

        if (!(actor_alias->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            actor_alias->creature.state_flags &= ~ACTOR_HOVERING;
        }

        actor_flags = actor_alias->creature.state_flags;
        actor_flags &= ~ACTOR_GROUNDED;
        actor_alias->creature.state_flags = actor_flags;
        actor_flags &= ACTOR_HOVERING;
        if (!actor_flags) {
            s16 landing_delta;
            s32 saved_bob_offset;
            saved_bob_offset = actor->action_work.height;
            actor->action_count = 0;
            actor->action_work.height = 0;
            actor->height_offset.value -= saved_bob_offset;
            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                landing_delta = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                              actor_alias->creature.ground_height - HEIGHT_STEP) -
                                actor_alias->creature.ground_height;
                if (landing_delta < actor->height_offset.parts.high) {
                    actor->height_offset.parts.high = landing_delta;
                    actor->fall_ticks = 0;
                    position->velocity_z.v = 0;
                    actor_alias->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {

            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
                sprite->frameTable == baloon_direction_frames) {
                s16 bob_frame;

                if (sprite->frame_index == 0 && sprite->frame_ticks == BALOON_IDLE_START_TICKS) {
                    actor->action_count = 0;
                }
                bob_frame = actor->action_count++;
                /* One full bob in BALOON_BOB_PERIOD updates. */
                actor->action_work.height =
                    -rsin(bob_frame * (ANGLE_FULL_TURN / BALOON_BOB_PERIOD)) << BALOON_BOB_SHIFT;
            }
            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                hover_limit = HOVER_HEIGHT;
                height = actor->height_offset.parts.high;
                sprite_flags_or_hover_offset = actor->height_offset.parts.high;
                if (hover_limit < height) {
                    next_offset = sprite_flags_or_hover_offset - HOVER_STEP;
                    actor->height_offset.parts.high = next_offset;
                } else {
                    above_band = height < HOVER_HEIGHT - HOVER_BAND;
                    if (above_band) {
                        next_offset = sprite_flags_or_hover_offset + HOVER_STEP;
                        actor->height_offset.parts.high = next_offset;
                    }
                }
            }
        }
    } else {
        if (sprite_flags_or_hover_offset & SPRITE_ANIM_PAUSED) {
            sprite->flags = sprite_flags_or_hover_offset & ~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        } else {
            sprite->flags = sprite_flags_or_hover_offset | SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        }
        actor_flags = actor_alias->creature.state_flags;
        actor_flags &= ~ACTOR_GROUNDED;
        actor_alias->creature.state_flags = actor_flags;
        actor_flags &= ACTOR_HOVERING;
        if (!actor_flags) {
            bob_offset = actor->action_work.height;
            actor->action_count = 0;
            actor->action_work.height = 0;
            actor->height_offset.value -= bob_offset;
            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_delta = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                             actor_alias->creature.ground_height - HEIGHT_STEP) -
                               actor_alias->creature.ground_height;
                if (ground_delta < actor->height_offset.parts.high) {
                    actor->height_offset.parts.high = ground_delta;
                    actor->fall_ticks = 0;
                    position->velocity_z.v = 0;
                    actor_alias->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
                sprite->frameTable == baloon_direction_frames) {
                s16 bob_frame;

                if (sprite->frame_index == 0 && sprite->frame_ticks == BALOON_IDLE_START_TICKS) {
                    actor->action_count = 0;
                }
                bob_frame = actor->action_count++;
                /* One full bob in BALOON_BOB_PERIOD updates. */
                actor->action_work.height =
                    -rsin(bob_frame * (ANGLE_FULL_TURN / BALOON_BOB_PERIOD)) << BALOON_BOB_SHIFT;
            }
            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                hover_limit = HOVER_HEIGHT;
                height = actor->height_offset.parts.high;
                sprite_flags_or_hover_offset = actor->height_offset.parts.high;
                if (hover_limit < height) {
                    next_offset = sprite_flags_or_hover_offset - HOVER_STEP;
                    actor->height_offset.parts.high = next_offset;
                } else {
                    above_band = height < HOVER_HEIGHT - HOVER_BAND;
                    if (above_band) {
                        next_offset = sprite_flags_or_hover_offset + HOVER_STEP;
                        actor->height_offset.parts.high = next_offset;
                    }
                }
            }
        }
    }

    actor_flags = actor_alias->creature.state_flags;
    if (actor_flags & ACTOR_REFRESH_GROUND) {
        actor_alias->creature.state_flags = actor_flags & ~ACTOR_REFRESH_GROUND;
        ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                      actor_alias->creature.ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            actor->height_offset.parts.high += actor_alias->creature.ground_height - ground_height;
            actor_alias->creature.ground_height = ground_height;
        }
    }
    if (actor->action_id != BALOON_STATE_CARRY_UP) {
        position->z.w.i =
            actor_alias->creature.ground_height + actor->height_offset.parts.high -
            actor->action_work.parts.high;
    } else {
        position->z.w.i = actor->height_offset.parts.high - actor->action_work.parts.high;
    }
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
