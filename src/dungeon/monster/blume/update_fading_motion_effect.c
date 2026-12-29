#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/blume.h"
#include "dungeon/monster/blume/fading_motion.h"
#include "shared/object_node.h"

/* Update the effect countdown and motion, fade its color, and flag expiration. */
void update_fading_motion_effect(BlumeFadingMotionBody *effect, ObjectPosition *transform, SpriteFrameState *sprite) {
    u16 height_step;
    u16 rise_step;
    u16 height;
    s16 ticks_left;

    effect->ticks_left--;
    if (effect->ticks_left < 8) {
        effect->width--;
    }

    if (effect->width < 2) {
        effect->width = 2;
    }

    if (effect->ticks_left < 10) {
        height_step = effect->height_step + 1;
        height = effect->height + height_step;
        effect->height_step = height_step;
        effect->height = height;
    } else {
        effect->height++;
    }

    if (effect->ticks_left < 11) {
        rise_step = effect->rise_step + 2;
        effect->rise_step = rise_step;
        transform->z.w.i -= rise_step;
    }

    ticks_left = effect->ticks_left;
    if (ticks_left < 5) {
        sprite->color.c.r = (effect->initial_red * ticks_left) / 5;
        sprite->color.c.g = (effect->initial_green * effect->ticks_left) / 5;
        sprite->color.c.b = (effect->initial_blue * effect->ticks_left) / 5;
    }

    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
