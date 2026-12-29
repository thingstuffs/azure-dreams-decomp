#include "shared/entity.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/monster/barong.h"


/* Grow the particle while its countdown is 5 or more and then shrink it; mark it for removal at zero or when off
 * screen. */
void tick_effect_scale_ramp(BarongScaleRampBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    u16 scale;

    effect->ticks_left--;
    if (effect->ticks_left >= 5) {
        scale = sprite->scale_y + 0x200;
    } else {
        scale = sprite->scale_y - 0x200;
    }

    sprite->scale_x = sprite->scale_y = scale;

    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }

    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(effect);
    }
}
