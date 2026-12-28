#include "common.h"

#include "engine/window/choice_info.h"
#include "engine/window.h"

/* Turns the overlay model's rotation_y down by 0x140 per call; at zero it clamps and hands the overlay to the
 * menu initializer selector. */
void rotate_overlay_y_toward_zero(WindowOverlayBody *overlay) {
    WindowModel *updated_state;

    overlay->head.draw.render.model->rotation.vy -= 0x140;
    updated_state = overlay->head.draw.render.model;
    if (updated_state->rotation.vy < 0) {
        updated_state->rotation.vy = 0;
        overlay->handler = &select_menu_initializer_from_message_handler;
    }
}
