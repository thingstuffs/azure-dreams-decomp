#include "common.h"
#include "engine/window.h"
#include "engine/message/controller.h"

/* On a reset request or finished[1] of 0xFF, request a reset, tell both window parts to close and wait for them. */
void await_window_signal(WindowObjectBody *window) {
    ScriptController *controller = window->controller;
    if ((controller->reset_requested == 1) || (window->head.finished[1] == WINDOW_CHILD_REQUEST_CLOSE)) {
        controller->reset_requested = 1;
        window->head.child_state[0] = WINDOW_PART_CLOSE;
        window->head.child_state[1] = WINDOW_PART_CLOSE;
        window->head.finished[1] = WINDOW_CHILD_PENDING;
        window->handler = &wait_both_window_flags;
    }
}
