#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "slus/imports.h"
#include "dungeon/monster/baloon.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/level/movement_limits.h"

/* Updates effect motion, terrain collisions, visual properties, and lifetime.
 * BUG: the velocity already includes the braking when a hit takes the step back in x or y, so the step back is too
 * short and the sprite ends less than one unit nearer the wall. */
void update_effect_collision_and_lifetime(OriginMotionEffectBody *effect, ObjectPosition *position,
                                          SpriteFrameState *sprite) {
    s32 current_z;
    s32 life_scale;
    u16 x;
    u16 z;

    position->z.v += effect->velocity_z;
    effect->velocity_z += effect->acceleration_z;

    x = position->x.w.i;
    z = position->z.w.i;
    current_z = position->z.w.i;
    if (sample_terrain_surface_height(x, position->y.w.i, z - 4) - 0x10 < current_z) {
        effect->velocity_z = 0;
        position->z.w.i = sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i - 4) - 17;
        position->z.w.frac = 0;
        if (effect->state == BALOON_PARTICLE_FALL) {
            effect->state = BALOON_PARTICLE_SLIDE;
        }
    }

    if (effect->state == BALOON_PARTICLE_SLIDE) {
        position->x.v += effect->velocity_x;
        effect->velocity_x += effect->acceleration_x;
        if (sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                          position->z.w.i) < TERRAIN_NO_FLOOR &&
            is_position_blocked_or_without_floor(position->x.w.i, position->y.w.i,
                                                 position->z.w.i) != 0) {
            position->x.v -= effect->velocity_x;
            effect->velocity_x = 0;
            effect->acceleration_x = 0;
        }

        position->y.v += effect->velocity_y;
        effect->velocity_y += effect->acceleration_y;
        if (sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                          position->z.w.i) < TERRAIN_NO_FLOOR &&
            is_position_blocked_or_without_floor(position->x.w.i, position->y.w.i,
                                                 position->z.w.i) != 0) {
            position->y.v -= effect->velocity_y;
            effect->velocity_y = 0;
            effect->acceleration_y = 0;
        }
    }

    life_scale = (effect->lifetime << 7) / effect->lifetime_divisor;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = life_scale;

    effect->animation_counter++;
    if (effect->animation_counter == 3) {
        advance_sprite_animation_and_textures(sprite);
        effect->animation_counter = 0;
    }

    sprite->scale_x += 0xC8;
    if (sprite->scale_x > ONE) {
        sprite->scale_x = ONE;
    }

    sprite->scale_y += 0xC8;
    if (sprite->scale_y > ONE) {
        sprite->scale_y = ONE;
    }

    effect->lifetime--;
    if (effect->lifetime <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
