#include "common.h"

#include "engine/object.h"
#include "engine/window.h"
#include "slus/data.h"

/* Create the attached message window, clear child state 0 and start rotating the window in. */
void init_window_object(WindowObjectBody *window) {
    init_attached_message_window_node(attached_window_node_storage, attached_window_object_storage, window, 0,
                                      window->controller);
    window->head.child_state[0] = 0;
    window->handler = &rotate_window_in_and_create_overlay;
}
