#include "engine/window/cursor_source.h"
#include "common.h"
#include "engine/message.h"
#include "engine/window/choice_info.h"
#include "slus/window_choice_data.h"
#include "engine/window.h"

/* Initializes the object from its linked message window and sets a 90-tick delay and next callback. */
void init_menu_choice_timed(WindowOverlayBody *object) {
    s16 adjusted_value;

    adjusted_value = object->message->row - (object->message->choice_count - 1);
    object->cursor_index = object->message->choice_selection;
    init_cursor_color_object(&menu_choice_cursor_storage, &menu_choice_display_data, &object->source, 1, adjusted_value,
                  object->message->controller);
    object->countdown = 0x5a;
    object->handler = update_menu_choice_timed;
}
