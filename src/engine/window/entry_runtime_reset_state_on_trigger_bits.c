#include "common.h"

#include "engine/window/model.h"
#include "engine/message.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "slus/data.h"

/* Initialize the object's runtime state and set its next handler. */
void create_window_cursor_and_install_reset(WindowOverlayBody *overlay) {
    create_cursor_object(triggered_cursor_node_storage, triggered_cursor_record_storage, overlay, WINDOW_ADVANCE_CURSOR,
        overlay->message->controller);
    overlay->head.child_state[WINDOW_ADVANCE_CURSOR] = 0;
    overlay->handler = &dismiss_advance_cursor_on_button_press;
}
