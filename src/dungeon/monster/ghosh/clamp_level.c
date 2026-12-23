/* Ghosh level clamping and actor animation, movement, and terrain updates. */

#include "common.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/game_state.h"
#include "dungeon/level/experience_data.h"
#include "slus/imports.h"
#include "dungeon/monster/ghosh.h"
#include "shared/dir_step.h"

#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "engine/object.h"
#include "dungeon/player/object.h"
#include "engine/texture.h"
#include "shared/object_node.h"
#include "dungeon/actor.h"


struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/action_log_codes.h"

/* Caps unsigned levels of 26 or higher at 25 and returns the 16-bit result. */
static __inline__ u16 clamp_level(u32 level)
{
    if (level >= 26)
        level = 25;
    return level;
}

/*
 * Initializes Ghosh's experience and scripted events, then runs callbacks, updates facing, and
 * resolves movement and ground height.
 */
void update_ghosh_actor(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite) {
    ActorActionHandler update_callback;
    ActorActionHandler paused_callback;
    s16 base_height;
    s32 view_direction;
    s16 direction_index;
    s16 prior_direction;
    s16 floor_height;
    ActorRecord *linked_actor;
    s32 level_seed;
    u8 * direction_animations;
    s32 actor_index;

    s16 prior_state;
    u16 sprite_flags;
    u32 scaled_level;
    u8 countdown;
    u8 fall_ticks;
    ActorRecord *linked_entry;
    ObjectNodeHeader *actor_header;
    ObjectNodeHeader *status_record;


    ActorRecord *actor;





    actor = entity;
    if (entity->experience == 0) {
        level_seed = GAME_STATE->ghosh_counter_low | (GAME_STATE->ghosh_counter_high << 8);
        scaled_level = (u32) level_seed >> 2;
        if (level_seed < 0) {
            scaled_level = (u32) (level_seed + 3) >> 2;
        }
        entity->experience = level_experience_table[clamp_level(scaled_level)] + 1;
        while (level_experience_table[actor->level + 1] <= actor->experience) {
            raise_entity_level(actor, 0);
        }
    }
    if (entity->tail.scratch.ghosh.progress.parts.mode != 0) {
        if ((g_dungeon_status.active_actor != 0) || ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 1)) {
            return;
        }
        if (entity->tail.scratch.ghosh.progress.parts.mode == (s16)g_dungeon_status.activity_counts.parts.pending_action_count) {
            GAME_STATE->log.head.flags |= LOG_SCRIPTED_SCENE;

            queue_pool_service_script(ghosh_encounter_end_script);
            actor->pending_turn_updates = 0;
            entity->action_phase = 0;
            entity->tail.scratch.ghosh.progress.parts.mode = 0;
            for (actor_index = 0; actor_index < 2; actor_index++) {
                linked_actor = dungeon_actor_ring_anchor->tail.player.familiars[actor_index];
                if (linked_actor != NULL) {
                    clear_actor_action_markers(linked_actor);
                    actor_header = NODE_HEADER(dungeon_actor_ring_anchor->tail.player.familiars[actor_index]);
                    *(u32 *)&actor_header->update_callback |= 0x80000000;
                }
            }
        }
    }

    if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
        for (actor_index = 1; actor_index >= 0; actor_index--) {
            linked_entry = dungeon_actor_ring_anchor->tail.player.familiars[actor_index];
            if (linked_entry != NULL) {
                NODE_HEADER(linked_entry)->sprite->flags &= ~SPRITE_UPDATED_THIS_FRAME;
            }
        }
    }
    if (entity->tail.scratch.ghosh.state != 0) {
        if (--entity->tail.scratch.ghosh.countdown == 0) {
            actor->flags14 &= ~ACTOR_MOTION_HELD;
            entity->tail.scratch.ghosh.state = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            status_record = entity->action_data.address;
            status_record->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        paused_callback = entity->action_callback.handler;
        if (paused_callback == &ghosh_action_resume_address) {
            paused_callback(entity, motion, sprite, actor);
            return;
        }
        actor->movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }
    prior_state = actor->pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(entity, motion, sprite, actor) == 0) {
        update_callback = entity->action_callback.handler;
        if (update_callback != 0) {
            update_callback(entity, motion, sprite, actor);
        }
        ghosh_callbacks[entity->action_id](entity, motion, sprite, actor);
        if (prior_state != actor->pending_turn_updates) {
            try_move_actor_to_valid_position(entity, motion, sprite, actor);
        }
        sprite_flags = sprite->flags;
        if (!(sprite_flags & SPRITE_OFFSCREEN)) {
            view_direction = VIEW_DIRECTION(actor->facing);
            prior_direction = entity->sprite_direction;
            direction_index = view_direction;
            if (prior_direction != direction_index) {
                direction_animations = sprite->frameTable;
                if (direction_animations != NULL) {
                    select_indirect_table_entry(sprite, direction_animations[direction_index], sprite->frame_index);
                }
                entity->sprite_direction = view_direction;
            }
            if (dir_sprite_flag[direction_index] != 0) {
                sprite->flags |= SPRITE_FLIP_X;
            } else {
                sprite->flags &= ~SPRITE_FLIP_X;
            }
            if (!(actor->flags1C & ACTOR_PARALYZED)) {
                if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                    advance_sprite_animation_and_textures(sprite);
                }
            } else {
                sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            }
            apply_monster_koyaw_data(actor->flags1C, &sprite->color);
        } else {
            if (sprite_flags & SPRITE_ANIM_PAUSED) {
                sprite->flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
            } else {
                sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
            }
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        if (entity->action_state_flags & ACTION_NO_GRAVITY) {
            entity->fall_ticks = 0;
        } else {
            motion->velocity_z.v += entity->fall_ticks * FALL_SPEED_PER_TICK;
            entity->fall_ticks++;
        }
        entity->height_offset.value += motion->velocity_z.v;
        if (!(entity->action_state_flags & ACTION_NO_LANDING)) {
            floor_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i, actor->ground_height - HEIGHT_STEP);
            if (floor_height < TERRAIN_NO_FLOOR) {
                base_height = actor->ground_height;
                if ((entity->height_offset.parts.high + base_height) < floor_height) {
                    actor->flags1C &= ~ACTOR_GROUNDED;
                } else {
                    if (floor_height >= base_height) {
                        entity->height_offset.value = 0;
                    } else {
                        entity->height_offset.parts.high = floor_height - actor->ground_height;
                    }
                    motion->velocity_z.v = 0;
                    actor->flags1C |= ACTOR_GROUNDED;
                    entity->fall_ticks = 0;
                }
                if (actor->flags1C & ACTOR_REFRESH_GROUND) {
                    actor->flags1C &= ~ACTOR_REFRESH_GROUND;
                    floor_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                        tile_center(sprite->tile_y),
                        actor->ground_height - HEIGHT_STEP);
                    entity->height_offset.parts.high += actor->ground_height - floor_height;
                    actor->ground_height = floor_height;
                }
                motion->z.w.i = actor->ground_height + entity->height_offset.parts.high;
                sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
                return;
            }
        }
        actor->flags1C &= ~ACTOR_GROUNDED;
        motion->z.w.i = actor->ground_height + entity->height_offset.parts.high;
        sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
    }
}
