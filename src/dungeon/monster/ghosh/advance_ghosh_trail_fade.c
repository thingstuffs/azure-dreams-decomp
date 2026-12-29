#include "dungeon/monster/ghosh.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"

/* Lowers the trail by two units and removes it when its color fade ends. */
void advance_ghosh_trail_fade(DampedFadeBody *fade, ObjectPosition *position) {
    s16 steps_left;

    position->z.v += WORLD_UNITS(2);
    fade->current.c.r = (fade->base_color.c.r * fade->remaining) / fade->total;
    fade->current.c.g = (fade->base_color.c.g * fade->remaining) / fade->total;
    fade->current.c.b = (fade->base_color.c.b * fade->remaining) / fade->total;
    steps_left = --fade->remaining;
    fade->color = fade->current.word;
    if (steps_left <= 0) {
        NODE_MARK_REMOVE(fade);
    }
}
