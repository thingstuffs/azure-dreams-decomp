#include "shared/entity.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/monster/barong.h"


/* Decrement the countdown, adjust both state values, and flag completion or cancellation. */
void tick_effect_scale_ramp(BarongScaleRampBody *countdown, ObjectPosition *unused, SpriteFrameState *sprite)
{
    u16 next_value;

    next_value = countdown->count - 1;
    countdown->count = next_value;
    if ((s16)next_value >= 5) {
        next_value = sprite->scale_y + 0x200;
    } else {
        next_value = sprite->scale_y - 0x200;
    }

    sprite->scale_y = next_value;
    sprite->scale_x = next_value;

    if ((s16)countdown->count <= 0) {
        NODE_HEADER(countdown)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }

    if (sprite->flags & 0x8000) {
        NODE_HEADER(countdown)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
