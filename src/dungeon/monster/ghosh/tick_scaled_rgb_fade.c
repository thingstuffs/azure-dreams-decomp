#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/object_flags.h"
#include "dungeon/monster/ghosh.h"

/* Update the fade color and mark completion when its countdown ends. */
void tick_scaled_rgb_fade(DampedFadeBody *fade, ObjectPosition *position) {
    s16 steps_left;

    position->z.v += WORLD_UNITS(1);
    fade->current.c.r = (fade->base_color.c.r * fade->remaining) / fade->total;
    fade->current.c.g = (fade->base_color.c.g * fade->remaining) / fade->total;
    fade->current.c.b = (fade->base_color.c.b * fade->remaining) / fade->total;
    steps_left = --fade->remaining;
    fade->color = fade->current.word;
    if (steps_left <= 0) {
        NODE_MARK_REMOVE(fade);
    }
}
