#include "town/scene.h"
#include "town/scene/animation.h"
#include "town/scene/motion.h"

/* Run one reel: speed it up, spin it or settle it, and draw its column at the current scroll offset. */
void old_slots_update_reel_scroll(SlotReelBody *reel) {
    s32 state = reel->state;

    switch (state) {
    case SLOT_REEL_DRAW:
        reel->scroll_pixels_per_tick = reel->scroll_y = 0;
        old_slots_draw_reel(reel->index, reel->strip_position, reel->scroll_y);
        reel->state = SLOT_REEL_STANDS;
        return;

    case SLOT_REEL_SPEEDS_UP:
        if (reel->spin_up_ticks++ & 1) {
            if (reel->scroll_pixels_per_tick < 12) {
                reel->scroll_pixels_per_tick++;
            } else {
                reel->state = SLOT_REEL_SPINS;
            }
        }

    /* fallthrough */
    case SLOT_REEL_SPINS:
        reel->scroll_y -= reel->scroll_pixels_per_tick;
        while (reel->scroll_y < 0) {
            reel->scroll_y += 32;
            reel->strip_position = (reel->strip_position + 1) % SLOTS_STRIP_LENGTH;
        }
        old_slots_draw_reel(reel->index, reel->strip_position, reel->scroll_y);
        break;

    case SLOT_REEL_STOPS:
        reel->scroll_y -= reel->scroll_y >> 2;
        if (reel->scroll_y < 4) {
            reel->scroll_y = 0;
            reel->state = SLOT_REEL_DRAW;
        }

        old_slots_draw_reel(reel->index, reel->strip_position, reel->scroll_y);

    /* fallthrough */
    case SLOT_REEL_STANDS:
        break;
    }
}
