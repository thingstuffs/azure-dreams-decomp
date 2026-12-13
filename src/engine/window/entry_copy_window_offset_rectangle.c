#include "common.h"

#include "engine/message.h"
#include "engine/script/vm.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "engine/window/message.h"

/* Selects a handler from the linked object, initializes its data, and sets its flag. */
void select_menu_initializer_from_message_handler(WindowOverlayBody *object) {
    MessageWindowHandler source_handler;

    source_handler = object->message->message_handler;
    if (source_handler == &advance_message_on_flag) {
        object->handler = &create_window_cursor_and_install_reset;
    } else if (source_handler == &advance_message_on_confirm_flag) {
        object->handler = &init_menu_choice_object;
    } else if (source_handler == &advance_message_on_input_flag) {
        object->handler = &init_menu_choice_timed;
    } else if (source_handler == &advance_message_on_ready_flag) {
        object->handler = &init_menu_choice_wide;
    } else if (source_handler == &noop_runtime_record_idle) {
        object->handler = &mark_menu_slot_used;
    }
    copy_window_offset_rectangle(&object->draw.textured, object->message);
    object->message->active = 1;
}
