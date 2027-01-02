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
static __inline__ u16 clamp_level(u32 level) {
    if (level >= 26)
        level = 25;
    return level;
}

/*
 * Initializes Ghosh's experience and scripted events, then runs callbacks, updates facing, and
 * resolves movement and ground height.
 */
void update_ghosh_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorActionHandler update_callback;
    ActorActionHandler choice_callback;
    s16 base_height;
    s32 view_direction;
    s16 direction_index;
    s16 prior_direction;
    s16 floor_height;
    ActorRecord *party_familiar;
    s32 ghosh_count;
    u8 *direction_animations;
    s32 actor_index;

    s16 previous_turn_updates;
    u16 sprite_flags;
    u32 scaled_level;
    ActorRecord *familiar;
    ObjectNodeHeader *familiar_header;
    ObjectNodeHeader *fade_node;

    ActorRecord *actor;

    actor = entity;
    if (entity->creature.experience == 0) {
        ghosh_count = GAME_STATE->ghosh_counter_low | (GAME_STATE->ghosh_counter_high << 8);
        scaled_level = ghosh_count;
        if (ghosh_count < 0) {
            scaled_level += 3;
        }
        scaled_level /= 4;
        entity->creature.experience = level_experience_table[clamp_level(scaled_level)] + 1;
        while (level_experience_table[actor->creature.level + 1] <= actor->creature.experience) {
            raise_entity_level(actor, LEVEL_UP_NO_MESSAGE);
        }
    }
    if (entity->tail.scratch.ghosh.mode != GHOSH_END_NOT_PENDING) {
        if ((g_dungeon_status.active_actor != NULL) ||
            ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 1)) {
            return;
        }
        if (entity->tail.scratch.ghosh.mode == (s16)g_dungeon_status.activity_counts.parts.pending_action_count) {
            GAME_STATE->log.head.flags |= LOG_SCRIPTED_SCENE;

            queue_pool_service_script(ghosh_encounter_end_script);
            actor->creature.pending_turn_updates = 0;
            entity->action_phase = 0;
            entity->tail.scratch.ghosh.mode = GHOSH_END_NOT_PENDING;
            for (actor_index = 0; actor_index < 2; actor_index++) {
                party_familiar = dungeon_player_actor->actor.tail.player.familiars[actor_index];
                if (party_familiar != NULL) {
                    clear_actor_action_markers(party_familiar);
                    familiar_header = NODE_HEADER(dungeon_player_actor->actor.tail.player.familiars[actor_index]);
                    *(u32 *)&familiar_header->update_callback |= NODE_CALLBACK_RUNS;
                }
            }
        }
    }

    if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
        for (actor_index = 1; actor_index >= 0; actor_index--) {
            familiar = dungeon_player_actor->actor.tail.player.familiars[actor_index];
            if (familiar != NULL) {
                NODE_HEADER(familiar)->sprite->flags &= ~SPRITE_UPDATED_THIS_FRAME;
            }
        }
    }
    if (entity->tail.scratch.ghosh.return_effect_active != GHOSH_RETURN_IDLE) {
        if (--entity->tail.scratch.ghosh.return_ticks_left == 0) {
            actor->creature.property_flags &= ~ACTOR_MOTION_HELD;
            entity->tail.scratch.ghosh.return_effect_active = GHOSH_RETURN_IDLE;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            fade_node = entity->action_data.nodes[0];
            fade_node->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        choice_callback = entity->action_callback.handler;
        if (choice_callback == &update_ghosh_turn) {
            choice_callback(entity, position, sprite, actor);
            return;
        }
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }
    previous_turn_updates = actor->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(entity, position, sprite, actor) == 0) {
        update_callback = entity->action_callback.handler;
        if (update_callback != NULL) {
            update_callback(entity, position, sprite, actor);
        }
        ghosh_callbacks[entity->action_id](entity, position, sprite, actor);
        if (previous_turn_updates != actor->creature.pending_turn_updates) {
            try_move_actor_to_valid_position(entity, position, sprite, actor);
        }
        sprite_flags = sprite->flags;
        if (!(sprite_flags & SPRITE_OFFSCREEN)) {
            view_direction = VIEW_DIRECTION(actor->creature.facing);
            prior_direction = entity->sprite_direction;
            direction_index = view_direction;
            if (prior_direction != direction_index) {
                direction_animations = sprite->frameTable;
                if (direction_animations != NULL) {
                    set_sprite_group_frame(sprite, direction_animations[direction_index], sprite->frame_index);
                }
                entity->sprite_direction = view_direction;
            }
            if (dir_sprite_flag[direction_index] != 0) {
                sprite->flags |= SPRITE_FLIP_X;
            } else {
                sprite->flags &= ~SPRITE_FLIP_X;
            }
            if (!(actor->creature.state_flags & ACTOR_PARALYZED)) {
                if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                    advance_sprite_animation_and_textures(sprite);
                }
            } else {
                sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            }
            apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
        } else {
            if (sprite_flags & SPRITE_ANIM_PAUSED) {
                sprite->flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
            } else {
                sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
            }
        }
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        if (entity->action_state_flags & ACTION_NO_GRAVITY) {
            entity->fall_ticks = 0;
        } else {
            position->velocity_z.v += entity->fall_ticks * FALL_SPEED_PER_TICK;
            entity->fall_ticks++;
        }
        entity->height_offset.v += position->velocity_z.v;
        if (!(entity->action_state_flags & ACTION_NO_LANDING)) {
            floor_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                         actor->creature.ground_height - HEIGHT_STEP);
            if (floor_height < TERRAIN_NO_FLOOR) {
                base_height = actor->creature.ground_height;
                if ((entity->height_offset.w.i + base_height) < floor_height) {
                    actor->creature.state_flags &= ~ACTOR_GROUNDED;
                } else {
                    if (floor_height >= base_height) {
                        entity->height_offset.v = 0;
                    } else {
                        entity->height_offset.w.i = floor_height - actor->creature.ground_height;
                    }
                    position->velocity_z.v = 0;
                    actor->creature.state_flags |= ACTOR_GROUNDED;
                    entity->fall_ticks = 0;
                }
                if (actor->creature.state_flags & ACTOR_REFRESH_GROUND) {
                    actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
                    floor_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                                                                 tile_center(sprite->tile_y),
                                                                 actor->creature.ground_height - HEIGHT_STEP);
                    entity->height_offset.w.i += actor->creature.ground_height - floor_height;
                    actor->creature.ground_height = floor_height;
                }
                position->z.w.i = actor->creature.ground_height + entity->height_offset.w.i;
                sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
                return;
            }
        }
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        position->z.w.i = actor->creature.ground_height + entity->height_offset.w.i;
        sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
    }
}
