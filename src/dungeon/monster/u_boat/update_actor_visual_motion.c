#include "dungeon/monster/u_boat_frames.h"
#include "common.h"
#include "shared/entity.h"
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
#include "dungeon/level/movement_limits.h"

/* Runs U-Boat's callbacks, facing, and motion, adds idle bobbing, and resolves falling and
 * terrain-relative height. */
void update_u_boat_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    FamiliarRecord *creature = &body->creature;
    s16 old_turn_updates;
    u16 sprite_flags;
    ActorActionHandler early_callback;
    ActorActionHandler callback;
    s16 floor_offset;
    s32 entity_flags;
    s32 onscreen_actor_flags;
    s32 offscreen_actor_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        early_callback = body->action_callback.handler;
        if (early_callback == update_u_boat_turn) {
            early_callback(body, position, sprite, body);
            return;
        }
        body->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    old_turn_updates = body->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(body, position, sprite, body) != 0) {
        return;
    }

    callback = body->action_callback.handler;
    if (callback != NULL) {
        callback(body, position, sprite, body);
    }
    uboat_callbacks[body->action_id](body, position, sprite, body);

    if (old_turn_updates != body->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(body, position, sprite, body);
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    if (!(body->creature.state_flags & ACTOR_HOVERING) &&
        !(body->action_state_flags & ACTION_NO_GRAVITY)) {
        position->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks++;
    } else {
        body->fall_ticks = 0;
    }
    body->height_offset.value += position->velocity_z.v;
    sprite_flags = sprite->flags;

    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        s16 view_direction;
        u16 facing_flags;

        view_direction = VIEW_DIRECTION(creature->facing);
        if (body->sprite_direction != view_direction) {
            u8 *facing_frames = sprite->frameTable;
            set_sprite_group_frame(sprite,
                                   facing_frames[view_direction],
                                   sprite->frame_index);
            body->sprite_direction = view_direction;
        }

        if (dir_sprite_flag[view_direction] != 0) {
            facing_flags = sprite->flags;
            facing_flags |= SPRITE_FLIP_X;
        } else {
            facing_flags = sprite->flags & ~SPRITE_FLIP_X;
        }
        sprite->flags = facing_flags;

        apply_actor_status_tint(creature->state_flags, &sprite->color);
        if (!(creature->state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            creature->state_flags &= ~ACTOR_HOVERING;
        }

        onscreen_actor_flags = creature->state_flags & ~ACTOR_GROUNDED;
        creature->state_flags = onscreen_actor_flags;
        if (onscreen_actor_flags & ACTOR_HOVERING) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
                sprite->frameTable == uboat_direction_frames) {
                s16 bob_tick = body->action_count++;

                body->action_work.height += rsin(bob_tick * U_BOAT_BOB_ANGLE_STEP) << U_BOAT_BOB_SHIFT;
            }

            floor_offset = HOVER_HEIGHT;
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                if (floor_offset < body->height_offset.parts.high) {
                    body->height_offset.parts.high -= HOVER_STEP;
                } else {
                    if (body->height_offset.parts.high < HOVER_HEIGHT - HOVER_BAND) {
                        body->height_offset.parts.high += HOVER_STEP;
                    }
                }
            }
        } else {
            s32 bob_offset = body->action_work.height;
            body->action_count = 0;
            body->action_work.height = 0;
            body->height_offset.value -= bob_offset;
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                floor_offset = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                             creature->ground_height - HEIGHT_STEP) -
                               creature->ground_height;
                if (floor_offset < body->height_offset.parts.high) {
                    body->height_offset.parts.high = floor_offset;
                    body->fall_ticks = 0;
                    position->velocity_z.v = 0;
                    creature->state_flags |= ACTOR_GROUNDED;
                }
            }
        }
    } else {
        if (sprite_flags & SPRITE_ANIM_PAUSED) {
            sprite->flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }

        offscreen_actor_flags = creature->state_flags & ~ACTOR_GROUNDED;
        creature->state_flags = offscreen_actor_flags;
        if (!(offscreen_actor_flags & ACTOR_HOVERING)) {
            s32 bob_offset = body->action_work.height;
            body->action_count = 0;
            body->action_work.height = 0;
            body->height_offset.value -= bob_offset;
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                floor_offset = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                             creature->ground_height - HEIGHT_STEP) -
                               creature->ground_height;
                if (floor_offset < body->height_offset.parts.high) {
                    body->height_offset.parts.high = floor_offset;
                    body->fall_ticks = 0;
                    position->velocity_z.v = 0;
                    creature->state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
                sprite->frameTable == uboat_direction_frames) {
                s16 bob_tick = body->action_count++;

                body->action_work.height += rsin(bob_tick * U_BOAT_BOB_ANGLE_STEP) << U_BOAT_BOB_SHIFT;
            }

            floor_offset = HOVER_HEIGHT;
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                if (floor_offset < body->height_offset.parts.high) {
                    body->height_offset.parts.high -= HOVER_STEP;
                } else if (body->height_offset.parts.high < HOVER_HEIGHT - HOVER_BAND) {
                    body->height_offset.parts.high += HOVER_STEP;
                }
            }
        }

        if (body->tail.scratch.u_boat.submerged != U_BOAT_SURFACED) {
            body->height_offset.parts.high = 0;
        }
    }

    entity_flags = creature->state_flags;
    if (entity_flags & ACTOR_REFRESH_GROUND) {
        s16 tile_height;

        creature->state_flags = entity_flags & ~ACTOR_REFRESH_GROUND;
        tile_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                    creature->ground_height - HEIGHT_STEP);
        if (tile_height < TERRAIN_NO_FLOOR) {
            body->height_offset.parts.high += creature->ground_height - tile_height;
            creature->ground_height = tile_height;
        }
    }

    position->z.w.i = creature->ground_height +
                      body->height_offset.parts.high - body->action_work.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
