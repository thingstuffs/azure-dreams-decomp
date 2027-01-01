#include "common.h"
#include "shared/object_node.h"

#include "engine/node.h"
#include "engine/object.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"

/* On removal, signal the parent and unlink the overlay. On close, dismiss both cursors and rotate out. Run the
 * handler unless removed. */
void update_window_overlay(WindowOverlayBody *overlay, ObjectPosition *position, SpriteFrameState *sprite,
                           s32 child_state) {
    WindowNodeHead *parent;
    ObjectNodeHeader *node;
    s32 remove = WINDOW_PART_REMOVE;

    if (overlay->head.active != 0) {
        parent = overlay->head.parent;
        child_state = parent->child_state[overlay->head.index];

        if (child_state == remove) {
            parent->finished[overlay->head.index] = WINDOW_CHILD_SIGNALED;
            clear_word(&overlay->head.draw.render.model->in_use);
            unlink_owner_list_node(&overlay->head.owner_link);
            node = NODE_HEADER(overlay);
            unlink_node(node);
            unlink_active_node(node);
            return;
        }

        if (child_state == WINDOW_PART_CLOSE) {
            overlay->head.child_state[WINDOW_ADVANCE_CURSOR] = remove;
            overlay->head.child_state[WINDOW_CHOICE_CURSOR] = remove;
            overlay->handler = rotate_window_overlay_out;
        }
    }

    overlay->handler(overlay, position, sprite, child_state);
}
