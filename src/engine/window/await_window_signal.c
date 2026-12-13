#include "common.h"
#include "engine/window.h"
#include "engine/message/controller.h"

/* Reset the state bytes and advance the callback when the shared flag or state requests it. */
void await_window_signal(WindowObjectBody *state) {
    ScriptController *controller = state->controller;
    if ((controller->reset_requested == 1) || (state->finished[1] == 0xFF)) {
        controller->reset_requested = 1;
        state->child_state[0] = 0xFE;
        state->child_state[1] = 0xFE;
        state->finished[1] = 0U;
        state->handler = &wait_both_window_flags;
    }
}
