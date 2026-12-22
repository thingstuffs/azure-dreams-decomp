#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/actor/effect.h"


/* Advance effect positions, fade the color, and flag expiration when the timer ends. */
void advance_effect_positions_and_fade(AngularSegmentBody *effect, ObjectPosition *positions, SpriteFrameState *sprite) {
    u8 intensity;

    positions->x.v += effect->step_x;
    positions->y.v += effect->step_y;
    positions->z.v += effect->step_z;

    positions->velocity_x.v += effect->step_x >> 1;
    positions->velocity_y.v += effect->step_y >> 1;
    positions->velocity_z.v += effect->step_z >> 1;

    intensity = sprite->color.c.r;
    intensity -= intensity / effect->fade_ticks;
    sprite->color.c.r = intensity;
    sprite->color.c.g = intensity;
    sprite->color.c.b = intensity;

    effect->fade_ticks--;
    if ((s16)effect->fade_ticks <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
