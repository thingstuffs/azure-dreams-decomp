#include "common.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor.h"
#include "shared/dungeon_status.h"



#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"





/* Runs object callbacks, applies movement and gravity, and updates ground height. */
void update_actor_gravity(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite) {
    ActorRecord *update_obj = actor;
    ActorActionHandler callback;
    s32 x;
    s32 y;
    s32 dx;
    s32 dy;
    s32 fall_offset;
    s32 fall_speed;
    u16 fall_flags;
    s16 ground_height;
    s16 base_height;
    s32 base_height_u;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        update_obj->movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }


    callback = update_obj->action_callback.handler;
    if (callback != 0) {
        callback(update_obj, motion, sprite, update_obj);
    }
    actor_gravity_callbacks[update_obj->action_id](update_obj, motion, sprite, update_obj);

    x = motion->x.v;
    dx = motion->velocity_x.v;
    y = motion->y.v;
    dy = motion->velocity_y.v;
    motion->x.v = x + dx;
    motion->y.v = y + dy;

    if (update_obj->action_state_flags & ACTION_NO_GRAVITY) {
        update_obj->fall_ticks = 0;
    } else {
        motion->velocity_z.v += (update_obj->fall_ticks) * FALL_SPEED_PER_TICK;
        update_obj->fall_ticks++;
    }
    fall_offset = actor->height_offset.value;
    fall_speed = motion->velocity_z.v;
    fall_flags = actor->action_state_flags;
    actor->height_offset.value = fall_offset + fall_speed;

    if (!(fall_flags & ACTION_NO_LANDING) && (ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
            (update_obj->ground_height) - HEIGHT_STEP)) < TERRAIN_NO_FLOOR) {
            base_height_u = (u16)update_obj->ground_height;
            base_height = update_obj->ground_height;
            if (actor->height_offset.parts.high + base_height < ground_height) {
                u16 object_flags = actor->action_state_flags;
                actor->action_state_flags = object_flags;
            } else {
                if (ground_height >= base_height) {
                    actor->height_offset.value = 0;
                } else {
                    actor->height_offset.parts.high = ground_height - base_height_u;
                }
                motion->velocity_z.v = 0;
                update_obj->flags1C |= ACTOR_GROUNDED;
                actor->fall_ticks = 0;
            }

            if ((update_obj->flags1C) & ACTOR_REFRESH_GROUND) {
                s32 tile_x;
                update_obj->flags1C &= ~ACTOR_REFRESH_GROUND;
                tile_x = (sprite->tile_x << 6) | 0x20;
                ground_height = sample_terrain_surface_height(tile_x, (sprite->tile_y << 6) | 0x20, (update_obj->ground_height) - HEIGHT_STEP);
                actor->height_offset.parts.high += (update_obj->ground_height) - ground_height;
                update_obj->ground_height = ground_height;
            }
    } else {
        update_obj->flags1C &= ~ACTOR_GROUNDED;
    }


    motion->z.w.i = (update_obj->ground_height) + actor->height_offset.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
    update_obj->flags1C |= ACTOR_ASLEEP;
}
