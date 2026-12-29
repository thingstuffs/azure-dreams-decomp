#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/ghosh.h"

/* Raises the trail copy by two units and fades its color over the remaining steps, then removes it. */
void update_rising_trail_rgb_fade(DampedFadeBody *fade, struct ObjectPosition *position) {
    s16 steps_left;

    position->z.v -= WORLD_UNITS(2);
    fade->current.c.r = (fade->base_color.c.r * fade->remaining) / fade->total;
    fade->current.c.g = (fade->base_color.c.g * fade->remaining) / fade->total;
    fade->current.c.b = (fade->base_color.c.b * fade->remaining) / fade->total;
    steps_left = --fade->remaining;
    fade->color = fade->current.word;
    if (steps_left <= 0) {
        NODE_MARK_REMOVE(fade);
    }
}
