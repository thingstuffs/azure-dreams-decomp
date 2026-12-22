#include "shared/entity.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/monster/barong.h"


/* Decrement the countdown, adjust both state values, and flag completion or cancellation. */
void tick_effect_scale_ramp(BarongScaleRampBody *countdown, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    u16 next_value;

    countdown->count--;
    if ((s16)countdown->count >= 5) {
        next_value = sprite->scale_y + 0x200;
    } else {
        next_value = sprite->scale_y - 0x200;
    }

    sprite->scale_x = sprite->scale_y = next_value;

    if ((s16)countdown->count <= 0) {
        NODE_MARK_REMOVE(countdown);
    }

    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(countdown);
    }
}
