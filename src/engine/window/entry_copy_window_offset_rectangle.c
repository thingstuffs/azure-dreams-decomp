#include "common.h"

#include "engine/message.h"
#include "engine/script/vm.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "engine/window/message.h"

/* Use the message handler to choose the overlay's cursor, menu or close action. Refresh the overlay texture
 * rectangle and mark the message active. */
void select_menu_initializer_from_message_handler(WindowOverlayBody *overlay) {
    MessageWindowHandler source_handler;

    source_handler = overlay->message->message_handler;
    if (source_handler == &advance_message_on_flag) {
        overlay->handler = &create_window_cursor_and_install_reset;
    } else if (source_handler == &advance_message_on_confirm_flag) {
        overlay->handler = &init_menu_choice_object;
    } else if (source_handler == &advance_message_on_input_flag) {
        overlay->handler = &init_menu_choice_timed;
    } else if (source_handler == &advance_message_on_ready_flag) {
        overlay->handler = &init_menu_choice_wide;
    } else if (source_handler == &noop_runtime_record_idle) {
        overlay->handler = &signal_window_close_to_parent;
    }
    copy_window_offset_rectangle(&overlay->head.draw.textured, overlay->message);
    overlay->message->active = 1;
}
