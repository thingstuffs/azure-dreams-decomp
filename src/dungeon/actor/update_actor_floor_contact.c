#include "common.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor.h"

#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"

/* During action selection only mask the path length. Otherwise run the Wall of Fire's actions, motion and landing,
 * then mark it asleep. */
void update_wall_of_fire(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *object = actor;
    register ObjectPosition *motion = position;
    SpriteFrameState *actor_sprite = sprite;
    ActorRecord *object_base = object;
    ActorActionHandler callback;
    ActorActionHandler wall_of_fire_action;
    s16 floor_height;
    u16 sprite_flags;
    u16 global_flags = g_dungeon_status.flags;

    if (global_flags & TURN_ACTORS_CHOOSE) {
        object_base->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    callback = object_base->action_callback.handler;
    if (callback != NULL) {
        callback(object_base, motion, actor_sprite, object_base);
    }
    wall_of_fire_action = floor_contact_callbacks[object_base->action_id];
    wall_of_fire_action(object_base, motion, actor_sprite, object_base);

    sprite_flags = actor_sprite->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        if (!(sprite_flags & SPRITE_UPDATED_THIS_FRAME)) {
            advance_sprite_animation_and_textures(actor_sprite);
        }
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (object->action_state_flags & ACTION_NO_GRAVITY) {
        object->fall_ticks = 0;
    } else {
        motion->velocity_z.v += object->fall_ticks * FALL_SPEED_PER_TICK;
        object->fall_ticks++;
    }
    object->height_offset.v += motion->velocity_z.v;

    if (!(object->action_state_flags & ACTION_NO_LANDING)) {
        floor_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                                                     (object_base->creature.ground_height) - HEIGHT_STEP);
        if (floor_height < TERRAIN_NO_FLOOR) {
            if (object->height_offset.w.i + object_base->creature.ground_height < floor_height) {
                /* Clears the bit in the 16-bit word action_state_flags, where it is not kept; no effect. */
                object->action_state_flags &= ~ACTOR_GROUNDED;
            } else {
                if (floor_height >= object_base->creature.ground_height) {
                    object->height_offset.v = 0;
                } else {
                    object->height_offset.w.i = floor_height - (object_base->creature.ground_height);
                }
                motion->velocity_z.v = 0;
                object_base->creature.state_flags |= ACTOR_GROUNDED;
                object->fall_ticks = 0;
            }

            if ((object_base->creature.state_flags) & ACTOR_REFRESH_GROUND) {
                object_base->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
                floor_height =
                    sample_terrain_surface_height(tile_center(actor_sprite->tile_x), tile_center(actor_sprite->tile_y),
                                                  (object_base->creature.ground_height) - HEIGHT_STEP);
                object->height_offset.w.i += (object_base->creature.ground_height) - floor_height;
                object_base->creature.ground_height = floor_height;
            }
        } else {
            object_base->creature.state_flags &= ~ACTOR_GROUNDED;
        }
    } else {
        object_base->creature.state_flags &= ~ACTOR_GROUNDED;
    }

    motion->z.w.i = (object_base->creature.ground_height) + object->height_offset.w.i;
    actor_sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
    object_base->creature.state_flags |= ACTOR_ASLEEP;
}
