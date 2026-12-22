#include "common.h"
#include "shared/object_node.h"

#include "engine/node.h"
#include "engine/object.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"

/* Handles active-object state transitions and dispatches the object's handler. */
void update_window_state(WindowOverlayBody *overlay, ObjectPosition *position, SpriteFrameState *sprite, s32 child_state)
{
    WindowObjectBody *parent;
    ObjectNodeHeader *node;
    s32 unset = 0xFF;

    if (overlay->active != 0) {
        parent = overlay->parent;
        child_state = parent->child_state[overlay->index];

        if (child_state == unset) {
            parent->finished[overlay->index] = 1;
            clear_word(&overlay->draw.render.model->unk_00);
            unlink_owner_list_node(&overlay->owner_link);
            node = NODE_HEADER(overlay);
            unlink_node(node);
            unlink_active_node(node);
            return;
        }

        if (child_state == 0xFE) {
            overlay->cursor_state[WINDOW_ADVANCE_CURSOR] = unset;
            overlay->cursor_state[WINDOW_CHOICE_CURSOR] = unset;
            overlay->handler = advance_cursor_extent;
        }
    }

    overlay->handler(overlay, position, sprite, child_state);
}
