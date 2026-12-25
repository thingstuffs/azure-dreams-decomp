#include "engine/window/model.h"
#include "common.h"
#include "engine/window.h"

#include "slus/data.h"

/* Increase the counter by 64 and advance the callback after it exceeds 1024. */
void advance_window_close_counter(WindowObjectBody *window) {
    WindowModel *counter_state;

    counter_state = window->render.model;
    counter_state->rotation_x += 0x40;
    if (window->render.model->rotation_x > ANGLE_QUARTER_TURN) {
        window->child_state[0] = 0xFF;
        window->child_state[1] = 0xFF;
        window->handler = &cleanup_window_object;
    }
}
