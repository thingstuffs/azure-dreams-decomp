#include "common.h"

#include "engine/object.h"
#include "engine/window.h"
#include "slus/data.h"

/* Initialize the object, clear its state byte, and set its next handler. */
void init_window_object(WindowObjectBody *object) {
    initialize_attached_message_window_node(&attached_window_node_storage, attached_window_object_storage, object, 0, object->controller);
    object->child_state[0] = 0;
    object->handler = &scroll_window_x;
}
