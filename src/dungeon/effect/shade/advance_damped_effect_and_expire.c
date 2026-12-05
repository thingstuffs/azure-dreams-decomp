#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/shade.h"
#include "shared/object_node.h"
#include "modules/dungeon_ovl_be1084.h"


/* Advance and damp effect motion, fade its colors, and flag expiration. */
void advance_damped_effect_and_expire(FadeEffect *effect, ObjectPosition *motion)
{
    s16 ticks_left;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_x.v /= 2;
    motion->velocity_y.v /= 2;
    motion->velocity_z.v /= 2;

    effect->current.color.red = (effect->base_color.c.r * effect->remaining) /
                effect->total;
    effect->current.color.green = (effect->base_color.c.g * effect->remaining) /
                effect->total;
    effect->current.color.blue = (effect->base_color.c.b * effect->remaining) /
                effect->total;

    ticks_left = (u16)effect->remaining - 1;
    effect->remaining = ticks_left;
    effect->output = effect->current.packed;
    if (ticks_left <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
