#include "common.h"

#include "engine/window.h"

/* Assigns advance_window_close_counter to objects with code 0x101. */
void wait_both_window_flags(WindowObjectBody *object) {
    if (object->finished[0] == 1 && object->finished[1] == 1) {
        object->handler = &advance_window_close_counter;
    }
}
