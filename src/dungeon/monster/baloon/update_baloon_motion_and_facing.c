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


/* Updates object callbacks, motion, sprite direction, and ground-relative height. */
/* Runs Baloon's callbacks, facing, and motion, adds its idle bob, and uses a separate height rule for
 * BALOON_STATE_CARRY_UP. */
void update_baloon_motion_and_facing(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s16 old_state;
    ActorRecord *base = actor;
    ActorActionHandler first_callback;
    ActorActionHandler dispatch_callback;
    s32 flags;
    s32 bob_offset;
    s16 ground_height;
    s32 height_adjust;
    s32 height;
    u16 part_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        first_callback = actor->action_callback.handler;
        if (first_callback == update_baloon_turn_action) {
            void *entry_obj = actor;

            first_callback(entry_obj, motion, sprite, entry_obj);
            return;
        }
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    old_state = actor->creature.pending_turn_updates;

    if (refresh_actor_facing_and_lifecycle(actor, motion, sprite, actor) != 0) {
        return;
    }
    dispatch_callback = actor->action_callback.handler;
    if (dispatch_callback != 0) {
        dispatch_callback(actor, motion, sprite, actor);
    }
    baloon_callbacks[actor->action_id](actor, motion, sprite, actor);
    if (old_state != actor->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(actor, motion, sprite, actor);
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (!(actor->creature.state_flags & ACTOR_HOVERING) &&
        !(actor->action_state_flags & ACTION_NO_GRAVITY)) {
        motion->velocity_z.v += actor->fall_ticks * FALL_SPEED_PER_TICK;
        actor->fall_ticks++;
    } else {
        actor->fall_ticks = 0;
    }

    actor->height_offset.value += motion->velocity_z.v;
    part_flags = sprite->flags;

    if (!(part_flags & SPRITE_OFFSCREEN)) {
        s32 view_direction;
        s32 direction_index;
        s16 page_index;
        u8 *page_table;

        view_direction = (g_game_work.view.camera_rotation.parts.viewAngle + base->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        direction_index = view_direction & DIRECTION_MASK;
        page_index = direction_index;
        if (actor->sprite_direction != page_index) {
            u8 *facing_frames = sprite->frameTable;
            set_sprite_group_frame(sprite,
                facing_frames[page_index],
                sprite->frame_index);
            actor->sprite_direction = direction_index;
        }
        page_table = dir_sprite_flag;
        if (page_table[page_index] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        apply_actor_status_tint(base->creature.state_flags, &sprite->color);

        if (!(base->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            base->creature.state_flags &= ~ACTOR_HOVERING;
        }

        flags = base->creature.state_flags;
        flags &= ~ACTOR_GROUNDED;
        base->creature.state_flags = flags;
        flags &= ACTOR_HOVERING;
        if (!flags) {
            s16 landing_delta;
            s32 landing_offset;
            landing_offset = actor->action_work.height;
            actor->action_count = 0;
            actor->action_work.height = 0;
            actor->height_offset.value -= landing_offset;
            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                landing_delta = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                                      base->creature.ground_height - HEIGHT_STEP) -
                        base->creature.ground_height;
                if (landing_delta < actor->height_offset.parts.high) {
                    actor->height_offset.parts.high = landing_delta;
                    actor->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    base->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {

            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
                sprite->frameTable == baloon_default_frames) {
                u16 bob_frame;

                if (sprite->frame_index == 0 && sprite->frame_ticks == 4) {
                    actor->action_count = 0;
                }
                bob_frame = actor->action_count;

                actor->action_count = bob_frame + 1;
                /* One turn for each run of baloon_default_frames, which takes 21 frames. */
                actor->action_work.height = -rsin((s16)bob_frame * (ANGLE_FULL_TURN / 21)) << 7;
            }
            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                height_adjust = HOVER_HEIGHT;
                height = actor->height_offset.parts.high;
                part_flags = actor->height_offset.parts.high;
                if (height_adjust < height) {
                    height_adjust = part_flags - HOVER_STEP;
                    actor->height_offset.parts.high = height_adjust;
                } else {
                    height_adjust = height < HOVER_HEIGHT - HOVER_BAND;
                    if (height_adjust) {
                        height_adjust = part_flags + HOVER_STEP;
                        actor->height_offset.parts.high = height_adjust;
                    }
                }
            }
        }
    } else {
        if (part_flags & SPRITE_ANIM_PAUSED) {
            sprite->flags = part_flags & 0x8FFF;
        } else {
            sprite->flags = part_flags | 0x7000;
        }
        flags = base->creature.state_flags;
        flags &= ~ACTOR_GROUNDED;
        base->creature.state_flags = flags;
        flags &= ACTOR_HOVERING;
        if (!flags) {
            bob_offset = actor->action_work.height;
            actor->action_count = 0;
            actor->action_work.height = 0;
            actor->height_offset.value -= bob_offset;
            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                                      base->creature.ground_height - HEIGHT_STEP) -
                        base->creature.ground_height;
                if (ground_height < actor->height_offset.parts.high) {
                    actor->height_offset.parts.high = ground_height;
                    actor->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    base->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
                sprite->frameTable == baloon_default_frames) {
                u16 bob_frame;

                if (sprite->frame_index == 0 && sprite->frame_ticks == 4) {
                    actor->action_count = 0;
                }
                bob_frame = actor->action_count;

                actor->action_count = bob_frame + 1;
                /* One turn for each run of baloon_default_frames, which takes 21 frames. */
                actor->action_work.height = -rsin((s16)bob_frame * (ANGLE_FULL_TURN / 21)) << 7;
            }
            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                height_adjust = HOVER_HEIGHT;
                height = actor->height_offset.parts.high;
                part_flags = actor->height_offset.parts.high;
                if (height_adjust < height) {
                    height_adjust = part_flags - HOVER_STEP;
                    actor->height_offset.parts.high = height_adjust;
                } else {
                    height_adjust = height < HOVER_HEIGHT - HOVER_BAND;
                    if (height_adjust) {
                        height_adjust = part_flags + HOVER_STEP;
                        actor->height_offset.parts.high = height_adjust;
                    }
                }
            }
        }
    }

    flags = base->creature.state_flags;
    if (flags & ACTOR_REFRESH_GROUND) {
        base->creature.state_flags = flags & ~ACTOR_REFRESH_GROUND;
        ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
            base->creature.ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            actor->height_offset.parts.high += base->creature.ground_height - ground_height;
            base->creature.ground_height = ground_height;
        }
    }
    if (actor->action_id != BALOON_STATE_CARRY_UP) {
        motion->z.w.i =
            base->creature.ground_height + actor->height_offset.parts.high -
            actor->action_work.parts.high;
    } else {
        motion->z.w.i = actor->height_offset.parts.high - actor->action_work.parts.high;
    }
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
