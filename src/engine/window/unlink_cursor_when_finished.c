#include "common.h"
#include "shared/object_node.h"

#include "engine/node.h"
#include "engine/object.h"
#include "engine/object/runtime_linked_node.h"
#include "engine/window.h"
#include "engine/window/cursor_body.h"
#include "engine/window/choice_info.h"

/* Cleans up and unlinks the node when its enabled cursor has status 0xFF. */
s32 unlink_cursor_when_finished(WindowRenderPrefix *render) {
    WindowCursorBody *state = (WindowCursorBody *)render;
    WindowOverlayBody *overlay;
    s16 index;
    ObjectNodeHeader *node;

    if (state->enabled == 0) {
        return 0;
    }

    overlay = state->overlay;
    index = state->cursor_offset;
    if (overlay->cursor_state[index] != 0xFF) {
        return 0;
    }

    overlay->finished[index] = 1;
    clear_word(&render->model->unk_00);
    unlink_owner_list_node(&state->owner_link);
    node = NODE_HEADER(render);
    unlink_node(node);
    unlink_active_node(node);
    return 1;
}
