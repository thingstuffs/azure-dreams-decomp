#include "common.h"
#include "town/minigame.h"

/* Accelerate the slot reel through a strip of 12 positions and ease its scroll offset back to zero when stopping. */
void update_slot_reel(SlotReelBody *reel) {
    switch (reel->state) {

    case SLOT_REEL_DRAW:
        reel->scroll_y = 0;
        reel->scroll_pixels_per_tick = 0;
        draw_scrolling_column(reel->index,
                              reel->strip_position,
                              reel->scroll_y);
        reel->state = SLOT_REEL_STANDS;
        return;

    case SLOT_REEL_SPEEDS_UP: {
        u16 tick;
        tick = reel->spin_up_ticks++;
        if ((tick & 1) != 0) {
            if (reel->scroll_pixels_per_tick < 12) {
                reel->scroll_pixels_per_tick++;
            } else {
                reel->state = SLOT_REEL_SPINS;
            }
        }
    }

    /* fallthrough */
    case SLOT_REEL_SPINS:
        reel->scroll_y -= reel->scroll_pixels_per_tick;
        if (reel->scroll_y < 0) {
            do {
                reel->scroll_y += 32;
                reel->strip_position = (reel->strip_position + 1) % SLOTS_STRIP_LENGTH;
            } while (reel->scroll_y < 0);
        }
        draw_scrolling_column(reel->index, reel->strip_position, reel->scroll_y);
        return;

    case SLOT_REEL_STOPS:
        reel->scroll_y -= reel->scroll_y >> 2;
        if (reel->scroll_y < 4) {
            reel->scroll_y = 0;
            reel->state = SLOT_REEL_DRAW;
        }
        draw_scrolling_column(reel->index,
                              reel->strip_position,
                              reel->scroll_y);
        return;

    case SLOT_REEL_STANDS:
        return;
    }
}
