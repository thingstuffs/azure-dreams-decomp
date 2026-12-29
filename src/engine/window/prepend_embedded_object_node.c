
#include "engine/object.h"
#include "engine/window/cursor_body.h"

void prepend_embedded_object_node(struct ScriptController *controller, WindowNodeHead *window) {
    window->owner_link.object = window;
    prepend_owner_list_node(controller, &window->owner_link);
}
