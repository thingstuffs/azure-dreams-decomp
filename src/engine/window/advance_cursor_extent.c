#include "common.h"
#include "shared/object_node.h"

#include "engine/node.h"
#include "engine/script/vm.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "shared/direction.h"

/* Rotate the overlay out, unlink it and signal its parent. */
void advance_cursor_extent(WindowOverlayBody *overlay)
{
    overlay->head.draw.render.model->rotation_y += 0x100;
    if (overlay->head.draw.render.model->rotation_y > ANGLE_QUARTER_TURN) {
        unlink_node(NODE_HEADER(overlay));
        overlay->handler = noop_after_cursor_extent_completion;
        overlay->head.parent->finished[overlay->head.index] = 1;
    }
}
