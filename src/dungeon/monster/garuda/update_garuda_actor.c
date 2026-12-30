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

/* Each landing or hover check samples the floor relative to the saved tile height. */
#define GARUDA_FLOOR_OFFSET(actor, pos) \
    (sample_terrain_surface_height((pos)->x.w.i, (pos)->y.w.i, \
        (actor)->creature.ground_height - HEIGHT_STEP) - (actor)->creature.ground_height)

/* Updates object callbacks, movement, facing, and terrain-relative height. */
void update_garuda_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 next_x;
    s32 next_y;
    ActorActionHandler update_callback;
    ActorRecord *actor = body;
    s32 state_flags;
    ActorActionHandler callback;
    s32 height_offset;
    s16 delta_or_height;
    u16 sprite_flags;
    s16 bob_phase;
    s32 bob_offset;
    s16 previous_turn_updates;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        callback = body->action_callback.handler;
        if (callback == update_garuda_turn) {
            callback(body, position, sprite, body);
            return;
        } else {
            body->creature.movement_queue_state &= PATH_LENGTH_MASK;
            return;
        }
    }

    previous_turn_updates = body->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(body, position, sprite, body) != 0) {
        return;
    }

    update_callback = body->action_callback.handler;
    if (update_callback != NULL) {
        update_callback(body, position, sprite, body);
    }
    garuda_callbacks[body->action_id](body, position, sprite, body);
    if (previous_turn_updates != body->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(body, position, sprite, body);
    }

    next_x = position->x.v + position->velocity_x.v;
    next_y = position->y.v + position->velocity_y.v;
    position->x.v = next_x;
    position->y.v = next_y;

    if (!(body->creature.state_flags & ACTOR_HOVERING) &&
        !(body->action_state_flags & ACTION_NO_GRAVITY)) {
        position->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks += 1;
    } else {
        body->fall_ticks = 0;
    }

    body->height_offset.value += position->velocity_z.v;

    sprite_flags = sprite->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        s16 direction = VIEW_DIRECTION(actor->creature.facing);

        if (body->sprite_direction != direction) {
            u8 *facing_frames = sprite->frameTable;
            set_sprite_group_frame(sprite, facing_frames[direction], sprite->frame_index);
            body->sprite_direction = direction;
        }
        if (dir_sprite_flag[direction] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }

        apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
        if (!(actor->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
        }

        state_flags = actor->creature.state_flags &= ~ACTOR_GROUNDED;
        if (!(state_flags & ACTOR_HOVERING)) {
            s16 landing_delta;
            s32 bob_height;
            bob_height = body->action_data.height;
            body->tail.scratch.garuda.bob_phase = 0;
            body->action_data.height = 0;
            body->height_offset.value -= bob_height;
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                landing_delta = GARUDA_FLOOR_OFFSET(actor, position);
                if (landing_delta < body->height_offset.parts.high) {
                    body->height_offset.parts.high = landing_delta;
                    body->fall_ticks = 0;
                    position->velocity_z.v = 0;
                    actor->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
                sprite->frameTable == garuda_hover_direction_frames) {
                bob_phase = body->tail.scratch.garuda.bob_phase++;
                body->action_data.height += rsin(bob_phase * GARUDA_BOB_ANGLE_STEP) << GARUDA_BOB_SHIFT;
            }
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                delta_or_height = GARUDA_FLOOR_OFFSET(actor, position);
                height_offset = body->height_offset.parts.high;
                if (height_offset > delta_or_height - GARUDA_MIN_CLEARANCE) {
                    body->height_offset.parts.high -= HOVER_STEP;
                } else if (height_offset < delta_or_height - GARUDA_MAX_CLEARANCE) {
                    body->height_offset.parts.high += HOVER_STEP;
                }
            }
        }
    } else {
        if (sprite_flags & SPRITE_ANIM_PAUSED) {
            sprite->flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }

        state_flags = actor->creature.state_flags &= ~ACTOR_GROUNDED;
        if (!(state_flags & ACTOR_HOVERING)) {
            bob_offset = body->action_data.height;
            body->tail.scratch.garuda.bob_phase = 0;
            body->action_data.height = 0;
            body->height_offset.value -= bob_offset;
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                delta_or_height = GARUDA_FLOOR_OFFSET(actor, position);
                if (delta_or_height < body->height_offset.parts.high) {
                    body->height_offset.parts.high = delta_or_height;
                    body->fall_ticks = 0;
                    position->velocity_z.v = 0;
                    actor->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
                sprite->frameTable == garuda_hover_direction_frames) {
                s16 wave_phase;
                wave_phase = body->tail.scratch.garuda.bob_phase++;
                body->action_data.height += rsin(wave_phase * GARUDA_BOB_ANGLE_STEP) << GARUDA_BOB_SHIFT;
            }
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                delta_or_height = GARUDA_FLOOR_OFFSET(actor, position);
                height_offset = body->height_offset.parts.high;
                if (height_offset > delta_or_height - GARUDA_MIN_CLEARANCE) {
                    body->height_offset.parts.high -= HOVER_STEP;
                } else if (height_offset < delta_or_height - GARUDA_MAX_CLEARANCE) {
                    body->height_offset.parts.high += HOVER_STEP;
                }
            }
        }
    }

    /* The tile centre supplies the new reference height for the next step. */
    if (actor->creature.state_flags & ACTOR_REFRESH_GROUND) {
        actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
        delta_or_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                        actor->creature.ground_height - HEIGHT_STEP);
        if (delta_or_height < TERRAIN_NO_FLOOR) {
            body->height_offset.parts.high += actor->creature.ground_height - delta_or_height;
            actor->creature.ground_height = delta_or_height;
        }
    }

    position->z.w.i = actor->creature.ground_height + body->height_offset.parts.high -
                      body->action_data.halves.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
