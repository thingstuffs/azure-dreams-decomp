#include "common.h"
#include "shared/object_node.h"
#include "dungeon/effect/state.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "slus.h"

/* Moves a particle with growing vertical acceleration, fades each color channel at its own rate and removes it when
 * its lifetime ends. */
void update_accelerating_fading_sprite(OppositeOffsetEffectBody *effect, ObjectPosition *position,
                                       SpriteFrameState *sprite) {
    s32 velocity_y;
    s32 velocity_z;
    s32 accel_z_step;
    u8 faded_red;
    u8 faded_green;
    u8 faded_blue;
    u8 red;
    u8 green;
    u8 blue;

    position->velocity_x.v += effect->acceleration_x;
    position->velocity_y.v += effect->acceleration_y;
    accel_z_step = effect->acceleration_z * effect->acceleration_step;
    position->velocity_z.v += accel_z_step;
    effect->acceleration_step++;
    velocity_y = position->velocity_y.v;
    velocity_z = position->velocity_z.v;
    position->x.v += position->velocity_x.v;
    position->y.v += velocity_y;
    position->z.v += velocity_z;
    advance_sprite_animation_and_textures(sprite);
    red = sprite->color.c.r;
    if (red != 0) {
        faded_red = red - effect->red_step;
        sprite->color.c.r = faded_red;
        if (faded_red >= 0x81) {
            sprite->color.c.r = COLOR_NEUTRAL_LEVEL;
        }
    }
    green = sprite->color.c.g;
    if (green != 0) {
        faded_green = green - effect->green_step;
        sprite->color.c.g = faded_green;
        if (faded_green >= 0x81) {
            sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
        }
    }
    blue = sprite->color.c.b;
    if (blue != 0) {
        faded_blue = blue - effect->blue_step;
        sprite->color.c.b = faded_blue;
        if (faded_blue >= 0x81) {
            sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        }
    }
    effect->lifetime--;
    if (effect->lifetime <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
