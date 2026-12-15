#include "common.h"

#include "engine/window/choice_info.h"
#include "engine/window.h"

/* Turns the overlay model's rotation_y down by 0x140 per call; at zero it clamps and hands the overlay to the
 * menu initializer selector. */
void scroll_window_y(WindowOverlayBody *object) {
    WindowModel *state;
    WindowModel *updated_state;

    state = object->draw.render.model;
    state->rotation_y = (u16) (state->rotation_y - 0x140);
    updated_state = object->draw.render.model;
    if ((s16) updated_state->rotation_y < 0) {
        updated_state->rotation_y = 0U;
        object->handler = &select_menu_initializer_from_message_handler;
    }
}
