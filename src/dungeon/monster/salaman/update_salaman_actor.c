#include "common.h"
#include "shared/entity.h"
#include "slus.h"
#include "slus/imports.h"
#include "dungeon/actor/motion.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"

#include "dungeon/actor.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon.h"

/* Updates object callbacks, motion, sprite direction, and height. */
void update_salaman_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 state_flags;
    u32 update_flags = g_dungeon_status.flags;
    ActorRecord *actor = body;
    ActorActionHandler callback;
    s16 direction;
    s32 part_flags;
    s32 sprite_offscreen;
    s32 refreshed_state;
    s32 sprite_paused;
    s32 updated_sprite_flags;
    s16 target_offset;
    s16 ground_height;
    u16 old_height;

    if (update_flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler early_callback = body->action_callback.handler;
        if (early_callback == update_salaman_turn) {
            early_callback(body, position, sprite, body);
            return;
        } else {
            body->creature.movement_queue_state &= PATH_LENGTH_MASK;
        }
        return;
    }

    if (refresh_actor_facing_and_lifecycle(body, position, sprite, body) != 0) {
        return;
    }

    callback = body->action_callback.handler;
    if (callback != NULL) {
        callback(body, position, sprite, body);
    }
    actor_facing_callbacks[body->action_id](body, position, sprite, body);

    if (body->tail.scratch.salaman.fade_complete == 0) {
        sprite->color.c.r += 4;
        sprite->color.c.g += 4;
        sprite->color.c.b += 4;
        if (sprite->color.c.r >= 0x40) {
            body->tail.scratch.salaman.fade_complete = 1;
        }
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    body->height_offset.value += position->velocity_z.v;

    part_flags = sprite->flags;
    sprite_offscreen = part_flags & SPRITE_OFFSCREEN;
    if (!sprite_offscreen) {
        direction = ((g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                     DIRECTION_SHIFT);
        direction &= DIRECTION_MASK;
        if (body->sprite_direction != direction) {
            SpriteSourceEntry **frames = body->action_data.frames;

            select_record_entry_and_value(sprite,
                                          frames[direction],
                                          sprite->frame_index);
            body->sprite_direction = direction;
        }

        if (dir_sprite_flag[direction] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
            apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
        } else {
            sprite->flags &=
                ~SPRITE_FLIP_X;
            apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
        }

        if (!(actor->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
        }

        if (actor->creature.state_flags & ACTOR_HOVERING) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                s16 phase = body->action_count++;
                body->action_work.height += rsin(phase * 0xAA) << 5;
            }

            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                s32 lower_edge = HOVER_HEIGHT;
                s16 height;
                sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                              actor->creature.ground_height - HEIGHT_STEP);
                height = body->height_offset.parts.high;
                if (lower_edge < height) {
                    body->height_offset.parts.high -= HOVER_STEP;
                } else if (height < HOVER_HEIGHT - HOVER_BAND) {
                    body->height_offset.parts.high += HOVER_STEP;
                }
            }
        } else {
            s32 height_adjustment = body->action_work.height;
            body->action_count = 0;
            body->action_work.height = 0;
            body->height_offset.value -= height_adjustment;
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                target_offset = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                              actor->creature.ground_height - HEIGHT_STEP) -
                                actor->creature.ground_height;
                old_height = body->height_offset.parts.high;
                if (body->height_offset.parts.high < target_offset) {
                    body->height_offset.parts.high = old_height + 8;
                    if (target_offset < body->height_offset.parts.high) {
                        body->height_offset.parts.high = target_offset;
                    }
                } else {
                    body->height_offset.parts.high = target_offset;
                }
            }
        }
    } else {
        sprite_paused = part_flags & SPRITE_ANIM_PAUSED;
        if (sprite_paused) {
            updated_sprite_flags = part_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            updated_sprite_flags = part_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        sprite->flags = updated_sprite_flags;
    }

    state_flags = actor->creature.state_flags;
    if (state_flags & ACTOR_REFRESH_GROUND) {
        refreshed_state = state_flags & ~ACTOR_REFRESH_GROUND;
        actor->creature.state_flags = refreshed_state;
        ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                      actor->creature.ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            body->height_offset.parts.high += actor->creature.ground_height - ground_height;
            actor->creature.ground_height = ground_height;
        }
    }

    position->z.w.i = actor->creature.ground_height +
                      body->height_offset.parts.high - body->action_work.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
