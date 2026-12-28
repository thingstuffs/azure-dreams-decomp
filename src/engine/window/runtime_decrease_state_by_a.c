#include "engine/window/model.h"
#include "common.h"

#include "engine/window.h"

/* Turns the window about x back by 0xA0, clamping below zero and advancing the handler. */
void finish_rotating_window_in(WindowObjectBody *window) {
    WindowModel *updated_state;

    window->head.draw.render.model->rotation.vx -= 0xA0;
    updated_state = window->head.draw.render.model;
    if (updated_state->rotation.vx < 0) {
        updated_state->rotation.vx = 0;
        window->handler = &await_window_signal;
    }
}
