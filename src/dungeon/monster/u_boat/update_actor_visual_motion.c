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


/* Update object callbacks, motion, facing, and ground-relative height. */
/* Runs U-Boat's callbacks, facing, and motion, adds idle bobbing, and resolves falling and
 * terrain-relative height. */
void update_actor_visual_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorRecord *base = body;
    s16 state_or_dir;
    s32 direction;
    s32 prior_state;
    s8 turn_updates;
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
    u16 bob_step;
    s32 bob_phase;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        paused_callback = body->action_callback.handler;
        if (paused_callback == update_actor_turn_and_action) {
            void *callback_obj = body;

            paused_callback(callback_obj, motion, sprite, callback_obj);
            return;
        }
        body->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    check_obj = body;
    check_motion = motion;
    check_part = sprite;
    turn_updates = body->creature.pending_turn_updates;
    check_context = body;
    state_or_dir = turn_updates;
    if (refresh_actor_facing_and_lifecycle(check_obj, check_motion, check_part, check_context) != 0) {
        return;
    }

    callback = body->action_callback.handler;
    if (callback != 0) {
        callback(body, motion, sprite, body);
    }
    uboat_callbacks[body->action_id](body, motion, sprite, body);

    prior_state = state_or_dir << 16;
    new_state = body->creature.pending_turn_updates;
    prior_state >>= 16;
    if (prior_state != new_state) {
        try_move_actor_to_valid_position(body, motion, sprite, body);
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (!(body->creature.state_flags & ACTOR_HOVERING) &&
        !(body->action_state_flags & ACTION_NO_GRAVITY)) {
        motion->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks++;
    } else {
        body->fall_ticks = 0;
    }
    body->height_offset.value += motion->velocity_z.v;
    part_flags = sprite->flags;

    if (!(part_flags & SPRITE_OFFSCREEN)) {
        u16 facing_flags;

        direction = VIEW_DIRECTION(base->creature.facing);
        state_or_dir = direction;
        if (body->sprite_direction != state_or_dir) {
            u8 *facing_frames = sprite->frameTable;
            set_sprite_group_frame(sprite,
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

        apply_actor_status_tint((base->creature.state_flags), &sprite->color);
        if (!((base->creature.state_flags) & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            base->creature.state_flags &= ~ACTOR_HOVERING;
        }

        normal_flags = (base->creature.state_flags) & ~ACTOR_GROUNDED;
        base->creature.state_flags = normal_flags;
        if (normal_flags & ACTOR_HOVERING) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
                sprite->frameTable == uboat_default_frames) {
                s32 bob_signed;

                bob_step = body->action_count++;
                bob_signed = bob_step << 16;
                bob_signed >>= 16;
                bob_phase = bob_signed * 0x55;
                body->action_work.height +=
                    rsin(bob_phase) << 4;
            }

            ground_height = HOVER_HEIGHT;
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                if (ground_height < body->height_offset.parts.high) {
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
                ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                                      base->creature.ground_height - HEIGHT_STEP) -
                        base->creature.ground_height;
                if (ground_height < body->height_offset.parts.high) {
                    body->height_offset.parts.high = ground_height;
                    body->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    base->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        }
    } else {
        if (part_flags & SPRITE_ANIM_PAUSED) {
            sprite->flags = part_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            sprite->flags = part_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }

        special_flags = (base->creature.state_flags) & ~ACTOR_GROUNDED;
        base->creature.state_flags = special_flags;
        if (!(special_flags & ACTOR_HOVERING)) {
            s32 bob_offset = body->action_work.height;
            body->action_count = 0;
            body->action_work.height = 0;
            body->height_offset.value -= bob_offset;
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                                      base->creature.ground_height - HEIGHT_STEP) -
                        base->creature.ground_height;
                if (ground_height < body->height_offset.parts.high) {
                    body->height_offset.parts.high = ground_height;
                    body->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    base->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
                sprite->frameTable == uboat_default_frames) {
                s32 bob_signed;

                bob_step = body->action_count++;
                bob_signed = bob_step << 16;
                bob_signed >>= 16;
                bob_phase = bob_signed * 0x55;
                body->action_work.height +=
                    rsin(bob_phase) << 4;
            }

            ground_height = HOVER_HEIGHT;
            if (!(body->action_state_flags & ACTION_NO_GRAVITY)) {
                if (ground_height < body->height_offset.parts.high) {
                    body->height_offset.parts.high -= HOVER_STEP;
                } else if (body->height_offset.parts.high < HOVER_HEIGHT - HOVER_BAND) {
                    body->height_offset.parts.high += HOVER_STEP;
                }
            }
        }

        if (body->tail.scratch.u_boat.submerged != 0) {
            body->height_offset.parts.high = 0;
        }
    }

    flags = (base->creature.state_flags);
    if (flags & ACTOR_REFRESH_GROUND) {
        base->creature.state_flags = flags & ~ACTOR_REFRESH_GROUND;
        ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
            base->creature.ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            body->height_offset.parts.high += base->creature.ground_height - ground_height;
            base->creature.ground_height = ground_height;
        }
    }

    motion->z.w.i = base->creature.ground_height +
        body->height_offset.parts.high - body->action_work.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
