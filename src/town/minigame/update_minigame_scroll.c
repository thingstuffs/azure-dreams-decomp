#include "common.h"
#include "town/minigame.h"


/* Updates scrolling through 12 positions, accelerating or settling according to state. */
void update_minigame_scroll(SlotReelBody *reel)
{
    switch (reel->state) {

    case SLOT_REEL_DRAW:
        reel->angle = 0;
        reel->step = 0;
        draw_scrolling_column(reel->index,
                      reel->symbol,
                      reel->angle);
        reel->state = SLOT_REEL_STANDS;
        return;

    case SLOT_REEL_SPEEDS_UP:
    {
        u16 tick;
        tick = reel->counter++;
        if ((tick & 1) != 0) {
            if (reel->step < 12) {
                reel->step++;
            } else {
                reel->state = SLOT_REEL_SPINS;
            }
        }
    }

    /* fallthrough */
    case SLOT_REEL_SPINS:
        reel->angle = reel->angle - reel->step;
        if (reel->angle < 0) {
            do {
                reel->angle += 32;
                reel->symbol = (reel->symbol + 1) % 12;
            } while (reel->angle < 0);
        }
        draw_scrolling_column(reel->index, reel->symbol, reel->angle);
        return;

    case SLOT_REEL_STOPS:
        reel->angle -= reel->angle >> 2;
        if (reel->angle < 4) {
            reel->angle = 0;
            reel->state = SLOT_REEL_DRAW;
        }
        draw_scrolling_column(reel->index,
                      reel->symbol,
                      reel->angle);
        return;

    case SLOT_REEL_STANDS:
        return;
    }
}
