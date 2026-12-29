#include "common.h"

#include "engine/window/choice_info.h"
#include "engine/window.h"

/* Turns the overlay model's rotation_y down by 0x140 per call; once below zero, sets it to 0 and goes on to the menu
 * initializer selector. */
void rotate_overlay_y_toward_zero(WindowOverlayBody *overlay) {
    WindowModel *model;

    overlay->head.draw.render.model->rotation.vy -= 0x140;
    model = overlay->head.draw.render.model;
    if (model->rotation.vy < 0) {
        model->rotation.vy = 0;
        overlay->handler = &select_menu_initializer_from_message_handler;
    }
}
