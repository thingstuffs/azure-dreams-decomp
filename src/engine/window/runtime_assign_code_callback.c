#include "common.h"

#include "engine/window.h"

/* Assigns advance_window_close_counter to objects with code 0x101. */
void wait_both_window_flags(WindowObjectBody *object) {
    /* BYTES: the closing test reads both aligned completion bytes in one halfword load. */
    if (*(u16 *)object->finished == 0x101) {
        object->handler = &advance_window_close_counter;
    }
}
