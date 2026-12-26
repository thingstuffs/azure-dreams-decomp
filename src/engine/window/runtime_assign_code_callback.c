#include "common.h"

#include "engine/window.h"

/* Assigns advance_window_close_counter to objects with code 0x101. */
void wait_both_window_flags(WindowObjectBody *window) {
    if (window->head.finished[0] == 1 && window->head.finished[1] == 1) {
        window->handler = &advance_window_close_counter;
    }
}
