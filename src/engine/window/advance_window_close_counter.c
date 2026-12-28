#include "engine/window/model.h"
#include "common.h"
#include "engine/window.h"

#include "slus/data.h"

/* Increase the counter by 64 and advance the callback after it exceeds 1024. */
void rotate_window_out_and_cleanup(WindowObjectBody *window) {
    WindowModel *counter_state;

    counter_state = window->head.draw.render.model;
    counter_state->rotation.vx += 0x40;
    if (window->head.draw.render.model->rotation.vx > ANGLE_QUARTER_TURN) {
        window->head.child_state[0] = WINDOW_PART_REMOVE;
        window->head.child_state[1] = WINDOW_PART_REMOVE;
        window->handler = &cleanup_window_object;
    }
}
