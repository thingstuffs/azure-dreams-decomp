#include "shared/object_node.h"
#include "dungeon/monster/kid.h"
#include "common.h"
#include "shared/object_flags.h"

/* Animate primitive colors and mark the effect finished when its timer expires. */
void animate_effect_colors(RandomlyRotatedOffsetEffectBody *effect_state, ObjectPosition *unused_position,
                           SpriteFrameState *sprite) {
    s32 scaled_color;
    s32 color_step;
    u8 color;

    sprite->angle_z += 0x320;

    if (effect_state->lifetime >= 51) {
        sprite->color.c.r = (effect_state->red * (65 - effect_state->lifetime)) / 14;
        sprite->color.c.g = (effect_state->green * (65 - effect_state->lifetime)) / 14;
        sprite->color.c.b = (effect_state->blue * (65 - effect_state->lifetime)) / 14;
    } else if (effect_state->lifetime < 26) {
        if (effect_state->lifetime >= 16) {
            color_step = (effect_state->red - effect_state->green) / (effect_state->lifetime - 15);
            color = effect_state->green + color_step;
            effect_state->green = color;
            sprite->color.c.g = color;

            color_step = (effect_state->red - effect_state->blue) / (effect_state->lifetime - 15);
            color = effect_state->blue + color_step;
            effect_state->blue = color;
            sprite->color.c.b = color;
        } else if (effect_state->lifetime >= 8) {
            sprite->color.c.r = (effect_state->red * (effect_state->lifetime - 8)) / 8;

            sprite->color.c.g = (effect_state->green * (effect_state->lifetime - 8)) / 8;

            scaled_color = effect_state->blue * (effect_state->lifetime - 8);
            sprite->color.c.b = scaled_color / 8;
        } else {
            effect_state->lifetime = 0;
        }
    }

    effect_state->lifetime--;
    if (effect_state->lifetime <= 0) {
        NODE_MARK_REMOVE(effect_state);
    }
}
