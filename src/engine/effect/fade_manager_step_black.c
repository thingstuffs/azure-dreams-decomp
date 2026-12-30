#include "common.h"

#include "engine/effect.h"
#include "engine/resource.h"

/* Darken and narrow the sprite. When horizontal scale reaches zero or less, set vertical scale to zero and clear
 * the manager's step and source flag. */
void fade_manager_step_black(
    FadeManagerBody *manager,
    ObjectPosition *unused_position,
    SpriteFrameState *sprite
    ) {
    s32 intensity;

    intensity = sprite->color.c.b - 0x10;
    sprite->scale_x -= ONE / 8;

    if (intensity < 0) {
        intensity = 0;
    }

    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;

    if ((s16)sprite->scale_x <= 0) {
        sprite->scale_y = 0;
        manager->step = NULL;
        clear_fade_has_source(manager, sprite);
    }
}
