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
void update_wall_of_storm(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 render_flags;
    ActorRecord *update_obj = body;
    ActorActionHandler callback;
    ActorActionHandler wall_of_storm_action;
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
    if (callback != NULL) {
        callback(update_obj, position, sprite, update_obj);
    }
    wall_of_storm_action = gravity_motion_callbacks[update_obj->action_id];
    wall_of_storm_action(update_obj, position, sprite, update_obj);

    render_flags = sprite->flags;
    if (!(render_flags & SPRITE_OFFSCREEN)) {
        if (!(render_flags & SPRITE_UPDATED_THIS_FRAME)) {
            advance_sprite_animation_and_textures(sprite);
        }
    }

    x = position->x.v;
    dx = position->velocity_x.v;
    y = position->y.v;
    dy = position->velocity_y.v;
    position->x.v = x + dx;
    position->y.v = y + dy;

    if (body->action_state_flags & ACTION_NO_GRAVITY) {
        body->fall_ticks = 0;
    } else {
        position->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks++;
    }
    fall_offset = body->height_offset.v;
    fall_speed = position->velocity_z.v;
    fall_flags = body->action_state_flags;
    body->height_offset.v = fall_offset + fall_speed;

    if (!(fall_flags & ACTION_NO_LANDING) &&
        (ground_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                       (update_obj->creature.ground_height) - HEIGHT_STEP)) <
            TERRAIN_NO_FLOOR) {
        base_height_u = (u16)update_obj->creature.ground_height;
        base_height = update_obj->creature.ground_height;
        if (body->height_offset.w.i + base_height < ground_height) {
            /* Clears the bit in the 16-bit word action_state_flags, where it is not kept; no effect. */
            body->action_state_flags &= ~ACTOR_GROUNDED;
        } else {
            if (ground_height >= base_height) {
                body->height_offset.v = 0;
            } else {
                body->height_offset.w.i = ground_height - base_height_u;
            }
            position->velocity_z.v = 0;
            update_obj->creature.state_flags |= ACTOR_GROUNDED;
            body->fall_ticks = 0;
        }

        if ((update_obj->creature.state_flags) & ACTOR_REFRESH_GROUND) {
            s32 center_x;
            update_obj->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
            center_x = tile_origin(sprite->tile_x) | TILE_SIZE / 2;
            ground_height = sample_terrain_surface_height(center_x, tile_origin(sprite->tile_y) | TILE_SIZE / 2,
                                                          (update_obj->creature.ground_height) - HEIGHT_STEP);
            body->height_offset.w.i += (update_obj->creature.ground_height) - ground_height;
            update_obj->creature.ground_height = ground_height;
        }
    } else {
        update_obj->creature.state_flags &= ~ACTOR_GROUNDED;
    }

    position->z.w.i = (update_obj->creature.ground_height) + body->height_offset.w.i;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
    update_obj->creature.state_flags |= ACTOR_ASLEEP;
}
