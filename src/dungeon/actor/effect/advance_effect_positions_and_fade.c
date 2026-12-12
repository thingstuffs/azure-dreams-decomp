#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/actor/effect.h"


/* Advance effect positions, fade the color, and flag expiration when the timer ends. */
void advance_effect_positions_and_fade(AngularSegmentBody *effect, ObjectPosition *positions, SpriteFrameState *color) {
    s16 ticks_left;
    u8 intensity;

    positions->x.v += effect->step_x;
    positions->y.v += effect->step_y;
    positions->z.v += effect->step_z;

    positions->velocity_x.v += effect->step_x >> 1;
    positions->velocity_y.v += effect->step_y >> 1;
    positions->velocity_z.v += effect->step_z >> 1;

    intensity = color->color.c.r;
    intensity -= intensity / effect->fade_ticks;
    color->color.c.r = intensity;
    color->color.c.g = intensity;
    color->color.c.b = intensity;

    ticks_left = (u16)effect->fade_ticks - 1;
    effect->fade_ticks = ticks_left;
    if ((ticks_left << 16) <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
