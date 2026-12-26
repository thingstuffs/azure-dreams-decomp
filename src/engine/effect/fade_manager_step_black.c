#include "common.h"

#include "engine/effect.h"
#include "engine/resource.h"

/* Fades the sprite to black and clears the manager's step when the timer expires. */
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
        manager->step = 0;
        clear_fade_has_source(manager, sprite);
    }
}
