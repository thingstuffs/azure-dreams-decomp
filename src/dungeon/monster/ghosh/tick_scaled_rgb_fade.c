#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/object_flags.h"
#include "dungeon/monster/ghosh.h"

/* Update the fade color and mark completion when its countdown ends. */
void tick_scaled_rgb_fade(GhoshTrailFade *fade, ObjectPosition *progress) {
    ObjectPosition *position = progress;
    s16 steps_left;

    position->z.v += 0x10000;
    fade->scaled.c.r = (fade->initial_color.c.r * fade->steps) / fade->divisor;
    fade->scaled.c.g = (fade->initial_color.c.g * fade->steps) / fade->divisor;
    fade->scaled.c.b = (fade->initial_color.c.b * fade->steps) / fade->divisor;
    steps_left = fade->steps - 1;
    fade->steps = steps_left;
    fade->color = fade->scaled.word;
    if ((steps_left << 16) <= 0) {
        NODE_HEADER(fade)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
