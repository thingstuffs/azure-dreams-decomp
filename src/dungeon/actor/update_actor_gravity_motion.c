#include "common.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "slus/imports.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"


#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"



/* Runs object callbacks, applies movement and gravity, and updates ground height. */
void dispatch_actor_actions_and_integrate_gravity(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite) {
    u16 render_flags;
    ActorRecord *update_obj = body;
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
        update_obj->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    callback = update_obj->action_callback.handler;
    if (callback != 0) {
        callback(update_obj, motion, sprite, update_obj);
    }
    gravity_motion_callbacks[update_obj->action_id](update_obj, motion, sprite, update_obj);

    render_flags = sprite->flags;
    if (!(render_flags & SPRITE_OFFSCREEN)) {
        if (!(render_flags & SPRITE_UPDATED_THIS_FRAME)) {
            advance_sprite_animation_and_textures(sprite);
        }
    }

    x = motion->x.v;
    dx = motion->velocity_x.v;
    y = motion->y.v;
    dy = motion->velocity_y.v;
    motion->x.v = x + dx;
    motion->y.v = y + dy;

    if (body->action_state_flags & ACTION_NO_GRAVITY) {
        body->fall_ticks = 0;
    } else {
        motion->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks++;
    }
    fall_offset = body->height_offset.value;
    fall_speed = motion->velocity_z.v;
    fall_flags = body->action_state_flags;
    body->height_offset.value = fall_offset + fall_speed;

    if (!(fall_flags & ACTION_NO_LANDING) && (ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
            (update_obj->creature.ground_height) - HEIGHT_STEP)) < TERRAIN_NO_FLOOR) {
        base_height_u = (u16)update_obj->creature.ground_height;
        base_height = update_obj->creature.ground_height;
        if (body->height_offset.parts.high + base_height < ground_height) {
            /* Clears the bit in the 16-bit word action_state_flags, where it is not kept; no effect. */
            body->action_state_flags &= ~ACTOR_GROUNDED;
        } else {
            if (ground_height >= base_height) {
                body->height_offset.value = 0;
            } else {
                body->height_offset.parts.high = ground_height - base_height_u;
            }
            motion->velocity_z.v = 0;
            update_obj->creature.state_flags |= ACTOR_GROUNDED;
            body->fall_ticks = 0;
        }

        if ((update_obj->creature.state_flags) & ACTOR_REFRESH_GROUND) {
            s32 center_x;
            update_obj->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
            center_x = tile_origin(sprite->tile_x) | TILE_SIZE / 2;
            ground_height = sample_terrain_surface_height(center_x, tile_origin(sprite->tile_y) | TILE_SIZE / 2, (update_obj->creature.ground_height) - HEIGHT_STEP);
            body->height_offset.parts.high += (update_obj->creature.ground_height) - ground_height;
            update_obj->creature.ground_height = ground_height;
        }
    } else {
        update_obj->creature.state_flags &= ~ACTOR_GROUNDED;
    }

    motion->z.w.i = (update_obj->creature.ground_height) + body->height_offset.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
    update_obj->creature.state_flags |= ACTOR_ASLEEP;
}
