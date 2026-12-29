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
void update_salaman_actor(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *part)
{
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
        if (early_callback == dispatch_actor_behavior_state) {
            early_callback(body, motion, part, body);
            return;
        } else {
            body->creature.movement_queue_state &= PATH_LENGTH_MASK;
        }
        return;
    }

    if (refresh_actor_facing_and_lifecycle(body, motion, part, body) != 0) {
        return;
    }

    callback = body->action_callback.handler;
    if (callback != 0) {
        callback(body, motion, part, body);
    }
    actor_facing_callbacks[body->action_id](body, motion, part, body);

    if (body->tail.scratch.salaman.fade_complete == 0) {
        part->color.c.r += 4;
        part->color.c.g += 4;
        part->color.c.b += 4;
        if (part->color.c.r >= 0x40) {
            body->tail.scratch.salaman.fade_complete = 1;
        }
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    body->height_offset.value += motion->velocity_z.v;

    part_flags = part->flags;
    sprite_offscreen = part_flags & SPRITE_OFFSCREEN;
    if (!sprite_offscreen) {
        direction = ((g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT);
        direction &= DIRECTION_MASK;
        if (body->sprite_direction != direction) {
            SpriteSourceEntry **frames = body->action_data.frames;

            select_record_entry_and_value(part,
                frames[direction],
                part->frame_index);
            body->sprite_direction = direction;
        }

        if (dir_sprite_flag[direction] != 0) {
            part->flags |= SPRITE_FLIP_X;
            apply_actor_status_tint(actor->creature.state_flags, &part->color);
        } else {
            part->flags &=
                ~SPRITE_FLIP_X;
            apply_actor_status_tint(actor->creature.state_flags, &part->color);
        }

        if (!(actor->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(part->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(part);
            }
        } else {
            part->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
        }

        if (actor->creature.state_flags & ACTOR_HOVERING) {
            if (!(part->flags & SPRITE_UPDATED_THIS_FRAME)) {
                s16 phase = body->action_count++;
                body->action_work.height += rsin(phase * 0xAA) << 5;
            }

            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                s32 min_height = HOVER_HEIGHT;
                s16 height;
                sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                    actor->creature.ground_height - HEIGHT_STEP);
                height = body->height_offset.parts.high;
                if (min_height < height) {
                    body->height_offset.parts.high -= HOVER_STEP;
                }
                else if (height < HOVER_HEIGHT - HOVER_BAND) {
                    body->height_offset.parts.high += HOVER_STEP;
                }
            }
        } else {
            s32 height_adjustment = body->action_work.height;
            body->action_count = 0;
            body->action_work.height = 0;
            body->height_offset.value -= height_adjustment;
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                target_offset = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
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
        part->flags = updated_sprite_flags;
    }

    state_flags = actor->creature.state_flags;
    if (state_flags & ACTOR_REFRESH_GROUND) {
        refreshed_state = state_flags & ~ACTOR_REFRESH_GROUND;
        actor->creature.state_flags = refreshed_state;
        ground_height = sample_terrain_surface_height(tile_center(part->tile_x), tile_center(part->tile_y),
            actor->creature.ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            body->height_offset.parts.high += actor->creature.ground_height - ground_height;
            actor->creature.ground_height = ground_height;
        }
    }

    motion->z.w.i = actor->creature.ground_height +
        body->height_offset.parts.high - body->action_work.parts.high;
    part->flags |= SPRITE_UPDATED_THIS_FRAME;
}
