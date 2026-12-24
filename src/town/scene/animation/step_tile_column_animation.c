#include "town/scene.h"
#include "town/scene/animation.h"
#include "town/scene/motion.h"

/* Advance the reel and draw its column at the current angle. */
void step_tile_column_animation(SlotReelBody *reel)
{
    s32 state = reel->state;

    switch (state) {
    case 0:
        reel->step = reel->angle = 0;
        draw_wrapped_tile_column(reel->index, reel->symbol, reel->angle);
        reel->state = 1;
        return;

    case 2:
        if (reel->counter++ & 1) {
            if (reel->step < 12) {
                reel->step++;
            } else {
                reel->state = 3;
            }
        }

    /* fallthrough */
    case 3:
        reel->angle -= reel->step;
        while (reel->angle < 0) {
            reel->angle += 32;
            reel->symbol = (reel->symbol + 1) % 12;
        }
        draw_wrapped_tile_column(reel->index, reel->symbol, reel->angle);
        break;

    case 4:
        reel->angle -= reel->angle >> 2;
        if (reel->angle < 4) {
            reel->angle = 0;
            reel->state = 0;
        }

        draw_wrapped_tile_column(reel->index, reel->symbol, reel->angle);

    /* fallthrough */
    case 1:
        break;
    }
}
