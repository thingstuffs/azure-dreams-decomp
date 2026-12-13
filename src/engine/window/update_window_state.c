#include "common.h"
#include "shared/object_node.h"

#include "engine/node.h"
#include "engine/object.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"

/* Handles active-object state transitions and dispatches the object's handler. */
void update_window_state(WindowOverlayBody *object, ObjectPosition *position, SpriteFrameState *sprite, s32 state)
{
    WindowObjectBody *parent;
    ObjectNodeHeader *node;
    s32 unset = 0xFF;

    if (object->active != 0) {
        parent = object->parent;
        state = parent->child_state[object->index];

        if (state == unset) {
            parent->finished[object->index] = 1;
            clear_word(&object->draw.render.model->unk_00);
            unlink_owner_list_node(&object->owner_link);
            node = NODE_HEADER(object);
            unlink_node(node);
            unlink_active_node(node);
            return;
        }

        if (state == 0xFE) {
            object->cursor_state[WINDOW_ADVANCE_CURSOR] = unset;
            object->cursor_state[WINDOW_CHOICE_CURSOR] = unset;
            object->handler = advance_cursor_extent;
        }
    }

    object->handler(object, position, sprite, state);
}
