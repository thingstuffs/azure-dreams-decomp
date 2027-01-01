#include "common.h"

#include "engine/window.h"

/* Once both finished flags of the window are 1, hands over to rotate_window_out_and_cleanup. */
void wait_both_window_flags(WindowObjectBody *window) {
    if (window->head.finished[0] == WINDOW_CHILD_SIGNALED && window->head.finished[1] == WINDOW_CHILD_SIGNALED) {
        window->handler = &rotate_window_out_and_cleanup;
    }
}
