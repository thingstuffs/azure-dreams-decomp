#include "common.h"
#include "frontend/card/slot_marker.h"
#include "frontend/card.h"

/* Clears the draw commands of the window's ten entries. */
void card_dev_clear_window_draw_commands(CardDevMenu10 *window) {
    s32 index;

    index = 0;
    do {
        window->entries[index]->display.draw_commands = NULL;
    } while (++index < 10);
}
