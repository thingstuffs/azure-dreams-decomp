#include "engine/window/model.h"
#include "common.h"

#include "engine/window.h"

/* Turns the window about x back by 0xA0, clamping below zero and advancing the handler. */
void finish_rotating_window_in(WindowObjectBody *window) {
    WindowModel *model;

    window->head.draw.render.model->rotation.vx -= 0xA0;
    model = window->head.draw.render.model;
    if (model->rotation.vx < 0) {
        model->rotation.vx = 0;
        window->handler = &await_window_signal;
    }
}
