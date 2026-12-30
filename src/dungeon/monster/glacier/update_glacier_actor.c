#include "engine/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "slus.h"
#include "dungeon/actor.h"
#include "engine/texture.h"
#include "dungeon/item.h"
#include "dungeon/monster/glacier.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "dungeon/level/movement_limits.h"

/* Runs entity callbacks, updates monster appearance, and advances motion with floor collision. */
void update_glacier_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorActionHandler callback;
    SpriteFrameState *sprite_alias = sprite;
    ActorRecord *actor = body;
    s32 direction;
    s16 direction_copy;
    s16 previous_turn_updates;
    void *call_entity;
    void *call_motion;
    SpriteFrameState *call_sprite;
    ActorRecord *call_actor;
    s16 direction_index;
    u16 sprite_flags;
    u16 new_flags;
    s16 floor_height;
    s16 ground_height;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler first_callback;

        first_callback = body->action_callback.handler;
        if (first_callback == update_glacier_turn) {
            first_callback(body, position, sprite, body);
            return;
        } else {
            body->creature.movement_queue_state &= PATH_LENGTH_MASK;
            return;
        }
    } else {
        call_entity = body;
        call_motion = position;
        call_sprite = sprite_alias;
        previous_turn_updates = body->creature.pending_turn_updates;
        call_actor = body;
    }

    if (refresh_actor_facing_and_lifecycle(call_entity, call_motion, call_sprite, call_actor) != 0) {
        return;
    }

    callback = body->action_callback.handler;
    if (callback != NULL) {
        callback(body, position, sprite_alias, body);
    }
    glacier_callbacks[body->action_id](body, position, sprite_alias, body);

    if (previous_turn_updates != body->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(body, position, sprite_alias, body);
    }

    sprite_flags = sprite_alias->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        direction = VIEW_DIRECTION(body->creature.facing);
        direction_copy = direction;
        direction_index = direction;

        if (body->sprite_direction != direction_index) {
            u8 *direction_frames = sprite_alias->frameTable;

            if (direction_frames != NULL) {
                set_sprite_group_frame(sprite_alias, direction_frames[direction_index],
                                       sprite_alias->frame_index);
            }
            body->sprite_direction = direction;
        }

        if (dir_sprite_flag[direction_copy] != 0) {
            sprite_alias->flags |= SPRITE_FLIP_X;
        } else {
            sprite_alias->flags &= ~SPRITE_FLIP_X;
        }

        if (!((actor->creature.state_flags) & ACTOR_PARALYZED)) {
            if (!(sprite_alias->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite_alias);
            }
        } else {
            sprite_alias->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        }

        if (!(actor->creature.state_flags & ACTOR_NO_STATUS_TINT)) {
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                s32 frame_index = sprite_alias->frame_index;
                s32 shade;
                if (frame_index == 0) {
                    sprite_alias->color.c.b = COLOR_NEUTRAL_LEVEL;
                    sprite_alias->color.c.g = COLOR_NEUTRAL_LEVEL;
                    sprite_alias->color.c.r = COLOR_NEUTRAL_LEVEL;
                } else {
                    if (frame_index == 1) {
                        shade = 0x64;
                    } else if (frame_index == 2) {
                        shade = 0x50;
                    } else if (frame_index == 3) {
                        shade = 0x64;
                    } else {
                        goto flags_done;
                    }
                    sprite_alias->color.c.b = shade;
                    sprite_alias->color.c.g = shade;
                    sprite_alias->color.c.r = shade;
                }
            } else {
                apply_actor_status_tint((actor->creature.state_flags),
                                        &sprite_alias->color);
            }
        }
    } else {
        new_flags = (sprite_flags & SPRITE_ANIM_PAUSED) ? (sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED)))
                                                        : (sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        sprite_alias->flags = new_flags;
    }

flags_done:
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    if (body->action_state_flags & ACTION_NO_GRAVITY) {
        body->fall_ticks = 0;
    } else {
        position->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        (body->fall_ticks)++;
    }

    body->height_offset.value += position->velocity_z.v;

    if (!(body->action_state_flags & ACTION_NO_LANDING) &&
        (floor_height = sample_terrain_surface_height(
             position->x.w.i, position->y.w.i, actor->creature.ground_height - HEIGHT_STEP)) < TERRAIN_NO_FLOOR) {
        ground_height = actor->creature.ground_height;
        if (body->height_offset.parts.high + ground_height < floor_height) {
            actor->creature.state_flags &= ~ACTOR_GROUNDED;
        } else if (floor_height >= ground_height) {
            body->height_offset.value = 0;
            position->velocity_z.v = 0;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->fall_ticks = 0;
        } else {
            body->height_offset.parts.high = floor_height - actor->creature.ground_height;
            position->velocity_z.v = 0;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->fall_ticks = 0;
        }
        if ((actor->creature.state_flags) & ACTOR_REFRESH_GROUND) {
            actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
            floor_height =
                sample_terrain_surface_height(tile_center(sprite_alias->tile_x), tile_center(sprite_alias->tile_y),
                                              actor->creature.ground_height - HEIGHT_STEP);
            body->height_offset.parts.high +=
                actor->creature.ground_height - floor_height;
            actor->creature.ground_height = floor_height;
        }
    } else {
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
    }
    position->z.w.i =
        actor->creature.ground_height + body->height_offset.parts.high;
    sprite_alias->flags |= SPRITE_UPDATED_THIS_FRAME;
}
