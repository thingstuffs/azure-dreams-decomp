#include "common.h"
#include "m2c_compat.h"

#include "engine/graphics.h"
#include "engine/node.h"
#include "engine/object.h"
#include "engine/window.h"

/* Cleans up a window whose two linked objects have finished and unlinks its node. */
void cleanup_window_object(WindowObjectBody *window) {
    ObjectNodeHeader *node;

    /* BYTES: the closing test reads both aligned completion bytes in one halfword load. */
    if (*(u16 *)window->finished == 0x101) {
        clear_graphics_record(window->controller);
        clear_word(&window->render.model->unk_00);
        unlink_owner_list_node(&window->owner_link);
        node = NODE_HEADER(window);
        unlink_node(node);
        unlink_active_node(node);
    }
}
