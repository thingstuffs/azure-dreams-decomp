#include "common.h"

#include "engine/graphics.h"
#include "engine/node.h"
#include "engine/object.h"
#include "engine/window.h"

/* Cleans up a window whose two linked objects have finished and unlinks its node. */
void cleanup_window_object(WindowObjectBody *window) {
    ObjectNodeHeader *node;

    if (window->head.finished[0] == WINDOW_CHILD_SIGNALED && window->head.finished[1] == WINDOW_CHILD_SIGNALED) {
        clear_script_controller_requests(window->controller);
        clear_word(&window->head.draw.render.model->in_use);
        unlink_owner_list_node(&window->head.owner_link);
        node = NODE_HEADER(window);
        unlink_node(node);
        unlink_active_node(node);
    }
}
