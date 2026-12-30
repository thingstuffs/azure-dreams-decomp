#include "engine/window/model.h"
#include "common.h"

#include "engine/window.h"
#include "engine/message/data.h"
#include "slus/data.h"

/* Decrease the stored value, clamp negatives to zero, and advance state below 0x100. */
void rotate_window_in_and_create_overlay(WindowObjectBody *window) {
    WindowModel *model;

    window->head.draw.render.model->rotation.vx -= 0xA0;
    model = window->head.draw.render.model;
    if (model->rotation.vx < 0) {
        model->rotation.vx = 0;
    }
    if (window->head.draw.render.model->rotation.vx < 0x100) {
        create_window_overlay_object(scrolling_window_node_storage, scrolling_window_display_storage,
                                     &message_window_object_template, window, 1, window->controller);
        window->head.child_state[1] = 0;
        window->handler = &finish_rotating_window_in;
    }
}
