#include "engine/window/cursor_source.h"
#include "common.h"
#include "engine/message.h"
#include "engine/window/choice_info.h"
#include "slus/window_choice_data.h"
#include "engine/window.h"
#include "engine/window/cursor_init.h"

/* Initializes the object from its linked message window and sets the next callback. */
void init_menu_choice_object(WindowOverlayBody *object) {
    MessageWindow *message;
    u8 selection;
    u8 choice_count;
    s16 index_offset;

    message = object->message;
    selection = message->choice_selection;
    choice_count = message->choice_count;
    index_offset = message->row - (choice_count - 1);
    object->cursor_index = selection;

    init_cursor_display_object(&menu_choice_cursor_storage, &menu_choice_display_data, &object->source, 1, index_offset,
                  object->message->controller);
    object->handler = handle_wrapping_menu_cursor_input;
}
