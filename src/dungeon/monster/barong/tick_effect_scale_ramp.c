#include "shared/entity.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/monster/barong.h"


/* Grow the particle while its countdown is 5 or more and then shrink it; mark it for removal at zero or when off
 * screen. */
void tick_effect_scale_ramp(BarongScaleRampBody *countdown, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    u16 next_value;

    countdown->ticks_left--;
    if (countdown->ticks_left >= 5) {
        next_value = sprite->scale_y + 0x200;
    } else {
        next_value = sprite->scale_y - 0x200;
    }

    sprite->scale_x = sprite->scale_y = next_value;

    if (countdown->ticks_left <= 0) {
        NODE_MARK_REMOVE(countdown);
    }

    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(countdown);
    }
}
