#include "common.h"
#include "shared/object_node.h"

#include "engine/node.h"
#include "engine/script/vm.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "shared/direction.h"

/* Rotate the overlay out, unlink it and signal its parent. */
void rotate_window_overlay_out(WindowOverlayBody *overlay) {
    overlay->head.draw.render.model->rotation.vy += 0x100;
    if (overlay->head.draw.render.model->rotation.vy > ANGLE_QUARTER_TURN) {
        unlink_node(NODE_HEADER(overlay));
        overlay->handler = noop_after_cursor_extent_completion;
        overlay->head.parent->finished[overlay->head.index] = WINDOW_CHILD_SIGNALED;
    }
}
