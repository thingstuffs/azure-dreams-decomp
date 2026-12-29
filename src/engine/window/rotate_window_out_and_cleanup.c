#include "engine/window/model.h"
#include "common.h"
#include "engine/window.h"

#include "slus/data.h"

/* Turn the window's model about x by 0x40 each call; past a quarter turn, remove both window parts and go on to
 * cleanup. */
void rotate_window_out_and_cleanup(WindowObjectBody *window) {
    WindowModel *model;

    model = window->head.draw.render.model;
    model->rotation.vx += 0x40;
    if (window->head.draw.render.model->rotation.vx > ANGLE_QUARTER_TURN) {
        window->head.child_state[0] = WINDOW_PART_REMOVE;
        window->head.child_state[1] = WINDOW_PART_REMOVE;
        window->handler = &cleanup_window_object;
    }
}
