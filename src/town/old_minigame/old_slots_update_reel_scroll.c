#include "town/scene.h"
#include "town/scene/animation.h"
#include "town/scene/motion.h"

/* Advance the reel and draw its column at the current angle. */
void old_slots_update_reel_scroll(SlotReelBody *reel)
{
    s32 state = reel->state;

    switch (state) {
    case SLOT_REEL_DRAW:
        reel->step = reel->angle = 0;
        old_slots_draw_reel(reel->index, reel->symbol, reel->angle);
        reel->state = SLOT_REEL_STANDS;
        return;

    case SLOT_REEL_SPEEDS_UP:
        if (reel->counter++ & 1) {
            if (reel->step < 12) {
                reel->step++;
            } else {
                reel->state = SLOT_REEL_SPINS;
            }
        }

    /* fallthrough */
    case SLOT_REEL_SPINS:
        reel->angle -= reel->step;
        while (reel->angle < 0) {
            reel->angle += 32;
            reel->symbol = (reel->symbol + 1) % 12;
        }
        old_slots_draw_reel(reel->index, reel->symbol, reel->angle);
        break;

    case SLOT_REEL_STOPS:
        reel->angle -= reel->angle >> 2;
        if (reel->angle < 4) {
            reel->angle = 0;
            reel->state = SLOT_REEL_DRAW;
        }

        old_slots_draw_reel(reel->index, reel->symbol, reel->angle);

    /* fallthrough */
    case SLOT_REEL_STANDS:
        break;
    }
}
