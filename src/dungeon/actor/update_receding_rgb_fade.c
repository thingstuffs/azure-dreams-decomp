#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/ghosh.h"

/* Raises the trail copy by two units and fades its color over the remaining steps, then removes it. */
void update_rising_trail_rgb_fade(GhoshTrailFade *fade, struct ObjectPosition *position) {
    s16 steps_left;

    position->z.v -= WORLD_UNITS(2);
    fade->scaled.c.r = (fade->initial_color.c.r * fade->steps) / fade->divisor;
    fade->scaled.c.g = (fade->initial_color.c.g * fade->steps) / fade->divisor;
    fade->scaled.c.b = (fade->initial_color.c.b * fade->steps) / fade->divisor;
    steps_left = --fade->steps;
    fade->color = fade->scaled.word;
    if (steps_left <= 0) {
        NODE_MARK_REMOVE(fade);
    }
}
