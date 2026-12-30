#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "dungeon/monster/ghosh.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/sys_flags.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/actor.h"
#include "dungeon/actor/position.h"
#include "dungeon/item.h"
#include "engine/object.h"

#include "engine/sprite/set_sprite_group_frame.h"
#include "slus.h"
#include "engine/texture.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/action_log_codes.h"

/* Updates actor callbacks, facing, movement, and floor contact. */
void update_selfi_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorActionHandler update_callback;
    ActorRecord *actor = entity;
    s16 previous_turn_updates;
    s16 view_direction;
    s16 direction_copy;
    ActorActionHandler early_callback;
    s16 floor_height;
    s16 ground_height;
    s16 direction_value;
    u8 *frame_entry;
    u8 *flip_entry;
    u16 sprite_flags;
    u16 offscreen_flag;
    u16 updated_flags;
    u16 pause_flag;
    s32 previous_direction;
    u8 *direction_frames;
    s32 slot_index;
    ActorRecord *familiar;

    if (entity->creature.property_flags & ACTOR_EVENT_PENDING) {
        entity->creature.property_flags &= ~ACTOR_EVENT_PENDING;
        queue_pool_service_script(ghosh_boss_flag_event_script);
        entity->creature.pending_turn_updates = 0;
        entity->action_phase = 0;
        entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
    }

    if (system_update_flags & LOG_SCRIPTED_SCENE) {
        for (slot_index = 1; slot_index >= 0; slot_index--) {
            familiar = dungeon_player_actor->actor.tail.player.familiars[slot_index];
            if (familiar != NULL) {
                (NODE_HEADER(familiar)->sprite)->flags &= ~SPRITE_UPDATED_THIS_FRAME;
            }
        }
    }

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        early_callback = entity->action_callback.handler;
        if (early_callback == update_selfi_turn) {
            early_callback(entity, position, sprite, actor);
            return;
        }
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    previous_turn_updates = actor->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(entity, position, sprite, actor) != 0) {
        return;
    }

    update_callback = entity->action_callback.handler;
    if (update_callback != NULL) {
        update_callback(entity, position, sprite, actor);
    }
    ghosh_selfi_action_handlers[entity->action_id](entity, position, sprite, actor);

    if (previous_turn_updates != actor->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(entity, position, sprite, actor);
    }

    sprite_flags = sprite->flags;
    offscreen_flag = sprite_flags & SPRITE_OFFSCREEN;
    if (offscreen_flag == 0) {
        view_direction = VIEW_DIRECTION(actor->creature.facing);
        previous_direction = entity->sprite_direction;
        direction_value = view_direction;
        direction_copy = view_direction;
        if (previous_direction != direction_value) {
            direction_frames = sprite->frameTable;
            if (direction_frames != NULL) {
                frame_entry = direction_frames + direction_value;
                set_sprite_group_frame(sprite,
                                       *frame_entry,
                                       sprite->frame_index);
            }
            entity->sprite_direction = view_direction;
        }

        flip_entry = dir_sprite_flag + direction_copy;
        if (*flip_entry != 0) {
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
        pause_flag = sprite_flags & SPRITE_ANIM_PAUSED;
        if (pause_flag != 0) {
            updated_flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            updated_flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        sprite->flags = updated_flags;
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    if (entity->action_state_flags & ACTION_NO_GRAVITY) {
        entity->fall_ticks = 0;
    } else {
        position->velocity_z.v += entity->fall_ticks * FALL_SPEED_PER_TICK;
        entity->fall_ticks++;
    }
    entity->height_offset.value += position->velocity_z.v;

    if (!(entity->action_state_flags & ACTION_NO_LANDING)) {
        floor_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                     actor->creature.ground_height - HEIGHT_STEP);
        if (floor_height < TERRAIN_NO_FLOOR) {
            ground_height = actor->creature.ground_height;
            if (entity->height_offset.parts.high + ground_height < floor_height) {
                actor->creature.state_flags &= ~ACTOR_GROUNDED;
            } else {
                if (floor_height >= ground_height) {
                    entity->height_offset.value = 0;
                } else {
                    entity->height_offset.parts.high = floor_height - ground_height;
                }
                position->velocity_z.v = 0;
                actor->creature.state_flags |= ACTOR_GROUNDED;
                entity->fall_ticks = 0;
            }

            if (actor->creature.state_flags & ACTOR_REFRESH_GROUND) {
                actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
                floor_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                             actor->creature.ground_height - HEIGHT_STEP);
                entity->height_offset.parts.high += actor->creature.ground_height - floor_height;
                actor->creature.ground_height = floor_height;
            }
        } else {
            actor->creature.state_flags &= ~ACTOR_GROUNDED;
        }
    } else {
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
    }
    position->z.w.i = actor->creature.ground_height + entity->height_offset.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
