#include "common.h"
#include "engine/window.h"
#include "engine/message/controller.h"

/* Reset the state bytes and advance the callback when the shared flag or state requests it. */
void await_window_signal(WindowObjectBody *window) {
    ScriptController *controller = window->controller;
    if ((controller->reset_requested == 1) || (window->finished[1] == 0xFF)) {
        controller->reset_requested = 1;
        window->child_state[0] = 0xFE;
        window->child_state[1] = 0xFE;
        window->finished[1] = 0;
        window->handler = &wait_both_window_flags;
    }
}
