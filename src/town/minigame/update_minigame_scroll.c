#include "common.h"
#include "town/minigame.h"


/* Updates scrolling through 12 positions, accelerating or settling according to state. */
void update_minigame_scroll(MinigameDisplayObjectsBody *scroll)
{
    s32 state;
    state = scroll->state;
    switch (state) {

    case 0:
        scroll->scroll_offset = 0;
        scroll->step = 0;
        draw_scrolling_column(scroll->column,
                      scroll->column_offset,
                      scroll->scroll_offset);
        scroll->state = 1;
        return;

    case 2:
    {
        u16 tick;
        tick = scroll->ticks;
        scroll->ticks = tick + 1;
        if ((tick & 1) != 0) {
            if (scroll->step < 12) {
                scroll->step++;
            } else {
                scroll->state = 3;
            }
        }
    }

    /* fallthrough */
    case 3:
        scroll->scroll_offset = scroll->scroll_offset - scroll->step;
        if ((s16)scroll->scroll_offset < 0) {
            do {
                scroll->scroll_offset += 32;
                scroll->column_offset = (scroll->column_offset + 1) % 12;
            } while ((s16)scroll->scroll_offset < 0);
        }
        draw_scrolling_column(scroll->column, scroll->column_offset, scroll->scroll_offset);
        return;

    case 4:
        scroll->scroll_offset -= (s32)(scroll->scroll_offset << 16) >> 18;
        if ((s16)scroll->scroll_offset < 4) {
            scroll->scroll_offset = 0;
            scroll->state = 0;
        }
        draw_scrolling_column(scroll->column,
                      scroll->column_offset,
                      scroll->scroll_offset);
        return;

    case 1:
        return;
    }
}
