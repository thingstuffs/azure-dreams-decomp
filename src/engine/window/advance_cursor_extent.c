#include "common.h"
#include "shared/object_node.h"

#include "engine/node.h"
#include "engine/script/vm.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"

/* Rotate the overlay out, unlink it and signal its parent. */
void advance_cursor_extent(WindowOverlayBody *state)
{
    state->draw.render.model->rotation_y += 0x100;
    if ((s16)state->draw.render.model->rotation_y >= 0x401) {
        unlink_node(NODE_HEADER(state));
        state->handler = noop_after_cursor_extent_completion;
        state->parent->finished[state->index] = 1;
    }
}
