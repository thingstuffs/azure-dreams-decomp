#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/texture.h"
#include "slus.h"
#include "dungeon/actor.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/monster/death.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"

/* Run entity callbacks and update motion, facing, and ground height. */
/* Runs Death state callbacks from death_slot_d_callbacks, updates sprite facing and height offsets, and resolves
 * ground contact. */
void update_entity_motion_facing_and_ground(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorActionHandler update_callback;
    ActorRecord *entity_base = entity;
    s16 old_state;
    s32 height_offset;
    s16 direction;
    s16 ground_height;
    s32 flags;
    s32 height_step;
    s32 state_check;
    s32 state_check_2;
    u16 initial_flags;
    u16 sprite_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler entry_callback;

        entry_callback = entity->action_callback.handler;
        if (entry_callback == death_slot_d_action_resume_address) {
            entry_callback(entity, motion, sprite, entity);
            return;
        }
        entity->movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    old_state = entity->pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(entity, motion, sprite, entity) != 0) {
        return;
    }

    update_callback = entity->action_callback.handler;

    if (update_callback != 0) {
        update_callback(entity, motion, sprite, entity);
    }
    death_slot_d_callbacks[entity->action_id](entity, motion, sprite, entity);
    state_check = old_state << 16;
    state_check >>= 16;
    if (state_check != entity->pending_turn_updates) {
        try_move_actor_to_valid_position(entity, motion, sprite, entity);
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
    } else {
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
    }

    if (!(entity->flags1C & ACTOR_HOVERING) &&
        !(entity->action_state_flags & ACTION_NO_GRAVITY)) {
        motion->velocity_z.v += entity->fall_ticks * FALL_SPEED_PER_TICK;
        entity->fall_ticks++;
    } else {
        entity->fall_ticks = 0;
    }
    entity->height_offset.value += motion->velocity_z.v;
    initial_flags = sprite->flags;

    if (!(initial_flags & SPRITE_OFFSCREEN)) {
        direction = VIEW_DIRECTION(entity_base->facing);
        if (entity->sprite_direction != direction) {
            u8 *facing_frames = sprite->frameTable;
            select_indirect_table_entry(sprite,
                facing_frames[direction],
                sprite->frame_index);
            entity->sprite_direction = direction;
        }
        if (dir_sprite_flag[direction] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        apply_monster_koyaw_data(entity_base->flags1C, &sprite->color);
        if (!(entity_base->flags1C & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            entity_base->flags1C &= ~ACTOR_HOVERING;
        }

        entity_base->flags1C &= ~ACTOR_GROUNDED;
        flags = entity_base->flags1C;
        if (flags & ACTOR_HOVERING) {
            sprite_flags = sprite->flags;
            if (!(sprite_flags & SPRITE_UPDATED_THIS_FRAME)) {
                u8 *direction_frames = sprite->frameTable;

                if (direction_frames == death_slot_d_direction_frames) {
                    if (sprite->frame_index == 3 && (sprite_flags & SPRITE_ANIM_STEPPED)) {
                        entity->tail.scratch.death.velocity = 0x60000;
                        entity->tail.scratch.death.acceleration = -0xD000;
                    }
                    entity->action_data.height += entity->tail.scratch.death.velocity;
                    entity->tail.scratch.death.velocity += entity->tail.scratch.death.acceleration;
                    if (entity->action_data.height <= 0) {
                        entity->action_data.height = 0;
                    }
                } else if (direction_frames == death_slot_d_hurt_direction_frames || direction_frames == death_slot_d_defeat_direction_frames) {
                    entity->action_data.height -= 0x40000;
                    if (entity->action_data.height <= 0) {
                        entity->action_data.height = 0;
                    }
                } else if (direction_frames != death_slot_d_leap_launch_direction_frames && direction_frames != death_slot_d_leap_land_direction_frames &&
                           direction_frames != death_slot_d_leap_recover_direction_frames) {
                    entity->action_data.height = 0;
                }
            }

            height_step = entity->action_state_flags & ACTION_NO_GRAVITY;
            if (height_step == 0) {
                flags = (u16)entity->height_offset.parts.high;
                height_offset = entity->height_offset.parts.high;
                if (height_step >= height_offset) {
                    height_step = height_offset < -8;
                    if (height_step != 0) {
                        height_step = flags + 8;
                        entity->height_offset.parts.high = height_step;
                    }
                } else {
                    height_step = flags - 8;
                    entity->height_offset.parts.high = height_step;
                }
            }
        } else {
            state_check_2 = entity->action_data.height;
            entity->tail.scratch.death.unk_B8 = 0;
            entity->action_data.height = 0;
            entity->height_offset.value += state_check_2;
            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                                              entity_base->ground_height - HEIGHT_STEP) -
                                entity_base->ground_height;
                if (ground_height < entity->height_offset.parts.high) {
                    entity->height_offset.parts.high = ground_height;
                    entity->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    entity_base->flags1C |= ACTOR_GROUNDED;
                }
            }
        }
    } else {
        if (initial_flags & SPRITE_ANIM_PAUSED) {
            sprite->flags = initial_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            sprite->flags = initial_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        entity_base->flags1C &= ~ACTOR_GROUNDED;
        flags = entity_base->flags1C;

        if (!(flags & ACTOR_HOVERING)) {
            s32 landing_step;

            landing_step = entity->action_data.height;
            entity->tail.scratch.death.unk_B8 = 0;
            entity->action_data.height = 0;
            entity->height_offset.value -= landing_step;
            if (!(entity->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                                              entity_base->ground_height - HEIGHT_STEP) -
                                entity_base->ground_height;
                if (ground_height < entity->height_offset.parts.high) {
                    entity->height_offset.parts.high = ground_height;
                    entity->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    entity_base->flags1C |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                u8 *direction_frames = sprite->frameTable;

                if (direction_frames == death_slot_d_direction_frames) {
                    entity->tail.scratch.death.velocity = 0;
                    entity->action_data.height = 0;
                } else if (direction_frames == death_slot_d_hurt_direction_frames || direction_frames == death_slot_d_defeat_direction_frames) {
                    entity->action_data.height -= 0x40000;
                    if (entity->action_data.height <= 0) {
                        entity->action_data.height = 0;
                    }
                } else if (direction_frames != death_slot_d_leap_launch_direction_frames && direction_frames != death_slot_d_leap_land_direction_frames &&
                           direction_frames != death_slot_d_leap_recover_direction_frames) {
                    entity->action_data.height = 0;
                }
            }

            height_step = entity->action_state_flags & ACTION_NO_GRAVITY;
            if (height_step == 0) {
                flags = (u16)entity->height_offset.parts.high;
                height_offset = entity->height_offset.parts.high;
                if (height_step < height_offset) {
                    height_step = flags - 8;
                    entity->height_offset.parts.high = height_step;
                } else {
                    height_step = height_offset < -8;
                    if (height_step != 0) {
                        height_step = flags + 8;
                        entity->height_offset.parts.high = height_step;
                    }
                }
            }
        }
    }
    flags = entity_base->flags1C;
    if (flags & ACTOR_REFRESH_GROUND) {
        entity_base->flags1C = flags & ~ACTOR_REFRESH_GROUND;
        ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                      entity_base->ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            entity->height_offset.parts.high =
                entity->height_offset.parts.high +
                (entity_base->ground_height - ground_height);
            entity_base->ground_height = ground_height;
        }
    }
    motion->z.w.i = entity_base->ground_height +
                     entity->height_offset.parts.high -
                     entity->action_data.halves.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
