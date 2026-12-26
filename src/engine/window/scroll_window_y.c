#include "common.h"

#include "engine/window/choice_info.h"
#include "engine/window.h"

/* Turns the overlay model's rotation_y down by 0x140 per call; at zero it clamps and hands the overlay to the
 * menu initializer selector. */
void scroll_window_y(WindowOverlayBody *overlay) {
    WindowModel *updated_state;

    overlay->head.draw.render.model->rotation_y -= 0x140;
    updated_state = overlay->head.draw.render.model;
    if (updated_state->rotation_y < 0) {
        updated_state->rotation_y = 0;
        overlay->handler = &select_menu_initializer_from_message_handler;
    }
}
