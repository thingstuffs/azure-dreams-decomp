#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "slus/imports.h"
#include "dungeon/monster/blume.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"


/* Applies damped motion and height limits, updates the object, and checks its lifetime. */
void update_damped_height_effect(DirectionalParticlesAndResetActorBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    s32 height;

    position->x.v += body->velocity_x;
    body->velocity_x = (body->velocity_x * 2) / 3;
    if (check_left_tile_and_center_height(position->x.w.i, position->y.w.i,
                           position->z.w.i) != 0) {
        position->x.v -= body->velocity_x;
        body->velocity_x = 0;
    }

    position->y.v += body->velocity_y;
    body->velocity_y = (body->velocity_y * 2) / 3;
    if (check_left_tile_and_center_height(position->x.w.i, position->y.w.i,
                           position->z.w.i) != 0) {
        position->y.v -= body->velocity_y;
        body->velocity_y = 0;
    }

    position->z.v += body->velocity_z;
    body->velocity_z += body->acceleration_z;

    height = position->z.w.i;
    if (sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                      position->z.w.i - 4) - 0x10 < height) {
        body->velocity_z = 0;
        position->z.w.i = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
            position->z.w.i - 4) - 0x11;
        position->z.w.frac = 0;
        if (body->hit_state == 0) {
            body->hit_state = 1;
            body->lifetime = 0;
        }
    }

    body->tick_count++;
    advance_sprite_animation_and_textures(sprite);
    body->lifetime--;
    if ((s16)body->lifetime <= 0) {
        NODE_MARK_REMOVE(body);
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(body);
    }
}
