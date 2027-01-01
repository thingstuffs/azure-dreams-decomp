#include "common.h"
#include "shared/object_node.h"

#include "engine/node.h"
#include "engine/object.h"
#include "engine/object/runtime_linked_node.h"
#include "engine/window.h"
#include "engine/window/cursor_body.h"
#include "engine/window/choice_info.h"

/* Cleans up and unlinks the node when its parent asks for its removal. */
s32 unlink_window_part_when_asked(WindowNodeHead *window) {
    WindowNodeHead *parent;
    s16 index;
    ObjectNodeHeader *node;

    if (window->active == 0) {
        return 0;
    }

    parent = window->parent;
    index = window->index;
    if (parent->child_state[index] != WINDOW_PART_REMOVE) {
        return 0;
    }

    parent->finished[index] = WINDOW_CHILD_SIGNALED;
    clear_word(&window->draw.render.model->in_use);
    unlink_owner_list_node(&window->owner_link);
    node = NODE_HEADER(window);
    unlink_node(node);
    unlink_active_node(node);
    return 1;
}
