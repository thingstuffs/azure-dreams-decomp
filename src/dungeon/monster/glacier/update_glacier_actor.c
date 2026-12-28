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
void update_glacier_actor(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorActionHandler callback;
    SpriteFrameState *monster = sprite;
    ActorRecord *actor = body;
    s32 direction;
    s16 direction_copy;
    s16 old_direction;
    void *call_entity;
    void *call_motion;
    void *call_monster;
    void *call_context;
    s16 direction_index;
    u16 monster_flags;
    u16 new_flags;
    s16 floor_height;
    s16 actor_height;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler first_callback;

        first_callback = body->action_callback.handler;
        if (first_callback == update_glacier_actor_behavior) {
            first_callback(body, motion, sprite, body);
            return;
        } else {
            body->creature.movement_queue_state &= PATH_LENGTH_MASK;
            return;
        }
    } else {
        call_entity = body;
        call_motion = motion;
        call_monster = monster;
        old_direction = body->creature.pending_turn_updates;
        call_context = body;
    }

    if (refresh_actor_facing_and_lifecycle(call_entity, call_motion, call_monster, call_context) != 0) {
        return;
    }

    callback = body->action_callback.handler;
    if (callback != 0) {
        callback(body, motion, monster, body);
    }
    glacier_callbacks[body->action_id](body, motion, monster, body);

    if (old_direction != body->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(body, motion, monster, body);
    }

    monster_flags = monster->flags;
    if (!(monster_flags & SPRITE_OFFSCREEN)) {
        direction = VIEW_DIRECTION(body->creature.facing);
        direction_copy = direction;
        direction_index = direction;

        if (body->sprite_direction != direction_index) {
            u8 *tile_map = monster->frameTable;

            if (tile_map != 0) {
                set_sprite_group_frame(monster, tile_map[direction_index],
                              monster->frame_index);
            }
            body->sprite_direction = direction;
        }

        if (dir_sprite_flag[direction_copy] != 0) {
            monster->flags |= SPRITE_FLIP_X;
        } else {
            monster->flags &= ~SPRITE_FLIP_X;
        }

        if (!((actor->creature.state_flags) & ACTOR_PARALYZED)) {
            if (!(monster->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(monster);
            }
        } else {
            monster->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        }

        if (!(actor->creature.state_flags & ACTOR_NO_STATUS_TINT)) {
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                s32 monster_state = monster->frame_index;
                s32 shade;
                if (monster_state == 0) {
                    monster->color.c.b = COLOR_NEUTRAL_LEVEL;
                    monster->color.c.g = COLOR_NEUTRAL_LEVEL;
                    monster->color.c.r = COLOR_NEUTRAL_LEVEL;
                } else {
                    if (monster_state == 1) {
                        shade = 0x64;
                    } else if (monster_state == 2) {
                        shade = 0x50;
                    } else if (monster_state == 3) {
                        shade = 0x64;
                    } else {
                        goto flags_done;
                    }
                    monster->color.c.b = shade;
                    monster->color.c.g = shade;
                    monster->color.c.r = shade;
                }
            } else {
                apply_actor_status_tint((actor->creature.state_flags),
                              &monster->color);
            }
        }
    } else {
        new_flags = (monster_flags & SPRITE_ANIM_PAUSED) ? (monster_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED))) : (monster_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        monster->flags = new_flags;
    }

flags_done:
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (body->action_state_flags & ACTION_NO_GRAVITY) {
        body->fall_ticks = 0;
    } else {
        motion->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        (body->fall_ticks)++;
    }

    body->height_offset.value += motion->velocity_z.v;

    if (!(body->action_state_flags & ACTION_NO_LANDING) && (floor_height = sample_terrain_surface_height(motion->x.w.i,
        motion->y.w.i,
                              actor->creature.ground_height - HEIGHT_STEP)) < TERRAIN_NO_FLOOR) {
        actor_height = actor->creature.ground_height;
        if (body->height_offset.parts.high + actor_height < floor_height) {
            actor->creature.state_flags &= ~ACTOR_GROUNDED;
        } else if (floor_height >= actor_height) {
            body->height_offset.value = 0;
            motion->velocity_z.v = 0;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->fall_ticks = 0;
        } else {
            body->height_offset.parts.high = floor_height - actor->creature.ground_height;
            motion->velocity_z.v = 0;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->fall_ticks = 0;
        }
        if ((actor->creature.state_flags) & ACTOR_REFRESH_GROUND) {
            actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
            floor_height = sample_terrain_surface_height(tile_center(monster->tile_x), tile_center(monster->tile_y),
                actor->creature.ground_height - HEIGHT_STEP);
            body->height_offset.parts.high +=
                actor->creature.ground_height - floor_height;
            actor->creature.ground_height = floor_height;
        }
    } else {
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
    }
    motion->z.w.i =
        actor->creature.ground_height + body->height_offset.parts.high;
    monster->flags |= SPRITE_UPDATED_THIS_FRAME;

}
