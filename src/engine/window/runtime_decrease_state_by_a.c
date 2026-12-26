#include "engine/window/model.h"
#include "common.h"

#include "engine/window.h"

/* Decreases the state field at offset 0x08 by 0xA0, clamping below zero and advancing the handler. */
void scroll_window_x_down_to_zero(WindowObjectBody *window) {
    WindowModel *updated_state;

    window->head.draw.render.model->rotation_x -= 0xA0;
    updated_state = window->head.draw.render.model;
    if (updated_state->rotation_x < 0) {
        updated_state->rotation_x = 0;
        window->handler = &await_window_signal;
    }
}
