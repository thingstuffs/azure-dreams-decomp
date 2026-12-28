#include "engine/graphics/select_sprite_entry_api.h"
#include "slus.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/direction.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/actor.h"
#include "sdk/libgte.h"
#include "dungeon/monster/hikewne_frames.h"


struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"

#include "dungeon/monster/hikewne.h"
#include "dungeon/item.h"
#include "engine/texture.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"



/* Update entity behavior, movement, directional animation, and ground height. */
/* Runs Hikewne state callbacks from hikewne_behavior_handlers, alternates its bobbing idle frames, and resolves ground
 * contact. */
void update_entity_movement_and_ground(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorRecord *entity_state = entity;
    s16 previous_state;
    s16 sprite_direction;
    s32 height_offset;
    s32 signed_tick;
    u32 bob_angle;
    s16 ground_height;
    s16 ground_delta;
    u16 sprite_flags;
    s32 bob_tick;
    u32 entity_flags;
    s32 bob_offset;
    ActorActionHandler pause_callback;
    ActorActionHandler update_callback;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        pause_callback = entity->action_callback.handler;
        if (pause_callback == update_hikewne_actor_behavior) {
            pause_callback(entity, motion, sprite, entity);
            return;
        }
        entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    previous_state = entity->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(entity, motion, sprite, entity) != 0) {
        return;
    }

    update_callback = entity->action_callback.handler;
    if (update_callback != 0) {
        update_callback(entity, motion, sprite, entity);
    }
    hikewne_behavior_handlers[entity->action_id](entity, motion, sprite, entity);
    if (previous_state != entity->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(entity, motion, sprite, entity);
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (!(entity->creature.state_flags & ACTOR_HOVERING) &&
        !(entity->action_state_flags & ACTION_NO_GRAVITY)) {
        motion->velocity_z.v += entity->fall_ticks * FALL_SPEED_PER_TICK;
        entity->fall_ticks++;
    } else {
        entity->fall_ticks = 0;
    }
    entity->height_offset.value += motion->velocity_z.v;
    sprite_flags = sprite->flags;

    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        u32 flip_flags;
        u32 airborne_flags;

        sprite_direction = VIEW_DIRECTION(entity_state->creature.facing);
        if (entity->sprite_direction != sprite_direction) {
            u8 *facing_frames = sprite->frameTable;
            set_sprite_group_frame(sprite,
                facing_frames[sprite_direction],
                sprite->frame_index);
            entity->sprite_direction = sprite_direction;
        }
        if (dir_sprite_flag[sprite_direction] != 0) {
            flip_flags = sprite->flags | SPRITE_FLIP_X;
        } else {
            flip_flags = sprite->flags & ~SPRITE_FLIP_X;
        }
        sprite->flags = flip_flags;
        apply_actor_status_tint(entity_state->creature.state_flags, &sprite->color);
        if (!(entity_state->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            entity_state->creature.state_flags &= ~ACTOR_HOVERING;
        }

        airborne_flags = entity_state->creature.state_flags & ~ACTOR_GROUNDED;
        entity_state->creature.state_flags = airborne_flags;
        airborne_flags &= ACTOR_HOVERING;
        if (!airborne_flags) {
            s32 offset = entity->action_work.height;
            entity->action_count = 0;
            entity->action_work.height = 0;
            entity->height_offset.value -= offset;
            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                    entity_state->creature.ground_height - HEIGHT_STEP);
                ground_delta = ground_height - entity_state->creature.ground_height;
                if (ground_delta < entity->height_offset.parts.high) {
                    entity->height_offset.parts.high = ground_delta;
                    entity->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    entity_state->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                if (sprite->frameTable == hikewne_direction_frames) {
                    if (sprite->frame_index == 0 && sprite->frame_ticks == 1) {
                        entity->action_count = 0;
                    }
                    bob_tick = entity->action_count++;
                    signed_tick = bob_tick;
                    /* One turn for each run of the two animations, which take 9 frames each. */
                    bob_angle = signed_tick * (ANGLE_FULL_TURN / 18);
                    entity->action_work.height = rsin(bob_angle) << 7;
                    if (sprite->frame_index == 3 && sprite->frame_ticks == 1) {
                        SELECT_VIEW_FRAMES(sprite, hikewne_alt_direction_frames, entity_state->creature.facing);
                    }
                } else if (sprite->frameTable == hikewne_alt_direction_frames) {
                    bob_tick = entity->action_count++;
                    signed_tick = bob_tick;
                    bob_angle = signed_tick * (ANGLE_FULL_TURN / 18);
                    entity->action_work.height = rsin(bob_angle) << 7;
                    if (sprite->frame_index == 3 && sprite->frame_ticks == 1) {
                        SELECT_VIEW_FRAMES(sprite, hikewne_direction_frames, entity_state->creature.facing);
                    }
                }
            }

            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                s32 height_adjust = HOVER_HEIGHT;
                height_offset = entity->height_offset.parts.high;
                entity_flags = (u16)entity->height_offset.parts.high;
                if (height_adjust < height_offset) {
                    height_adjust = entity_flags - HOVER_STEP;
                    entity->height_offset.parts.high = height_adjust;
                } else {
                    height_adjust = height_offset < HOVER_HEIGHT - HOVER_BAND;
                    if (height_adjust) {
                        height_adjust = entity_flags + HOVER_STEP;
                        entity->height_offset.parts.high = height_adjust;
                    }
                }
            }
        }
    } else {
        sprite->flags = (sprite_flags & SPRITE_ANIM_PAUSED)
            ? (sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED)))
        : (sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        entity_state->creature.state_flags &= ~ACTOR_GROUNDED;
        if (!(entity_state->creature.state_flags & ACTOR_HOVERING)) {
            bob_offset = entity->action_work.height;
            entity->action_count = 0;
            entity->action_work.height = 0;
            entity->height_offset.value -= bob_offset;
            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                    entity_state->creature.ground_height - HEIGHT_STEP);
                ground_delta = ground_height - entity_state->creature.ground_height;
                if (ground_delta < entity->height_offset.parts.high) {
                    entity->height_offset.parts.high = ground_delta;
                    entity->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    entity_state->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                if (sprite->frameTable == hikewne_direction_frames) {
                    if (sprite->frame_index == 0 && sprite->frame_ticks == 1) {
                        entity->action_count = 0;
                    }
                    bob_tick = entity->action_count++;
                    signed_tick = bob_tick;
                    /* One turn for each run of the two animations, which take 9 frames each. */
                    bob_angle = signed_tick * (ANGLE_FULL_TURN / 18);
                    entity->action_work.height = rsin(bob_angle) << 7;
                    if (sprite->frame_index == 3 && sprite->frame_ticks == 1) {
                        SELECT_VIEW_FRAMES(sprite, hikewne_alt_direction_frames, entity_state->creature.facing);
                    }
                } else if (sprite->frameTable == hikewne_alt_direction_frames) {
                    bob_tick = entity->action_count++;
                    signed_tick = bob_tick;
                    bob_angle = signed_tick * (ANGLE_FULL_TURN / 18);
                    entity->action_work.height = rsin(bob_angle) << 7;
                    if (sprite->frame_index == 3 && sprite->frame_ticks == 1) {
                        SELECT_VIEW_FRAMES(sprite, hikewne_direction_frames, entity_state->creature.facing);
                    }
                }
            }

            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                s32 height_adjust = HOVER_HEIGHT;
                height_offset = entity->height_offset.parts.high;
                entity_flags = (u16)entity->height_offset.parts.high;
                if (height_adjust < height_offset) {
                    height_adjust = entity_flags - HOVER_STEP;
                    entity->height_offset.parts.high = height_adjust;
                } else {
                    height_adjust = height_offset < HOVER_HEIGHT - HOVER_BAND;
                    if (height_adjust) {
                        height_adjust = entity_flags + HOVER_STEP;
                        entity->height_offset.parts.high = height_adjust;
                    }
                }
            }
        }
    }

    entity_flags = entity_state->creature.state_flags;
    if (entity_flags & ACTOR_REFRESH_GROUND) {
        entity_state->creature.state_flags = entity_flags & ~ACTOR_REFRESH_GROUND;
        ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
            entity_state->creature.ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            entity->height_offset.parts.high =
                (entity_state->creature.ground_height - ground_height) +
                entity->height_offset.parts.high;
            entity_state->creature.ground_height = ground_height;
        }
    }

    motion->z.w.i = entity_state->creature.ground_height +
        entity->height_offset.parts.high - entity->action_work.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
