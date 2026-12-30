#include "common.h"
#include "engine/message.h"
#include "engine/window/choice_info.h"
#include "slus/window_choice_data.h"
#include "engine/window.h"
#include "engine/window/cursor_init.h"

/* Place the cursor using the message's selection and first choice row, then enable wrapping navigation. */
void init_menu_choice_object(WindowOverlayBody *overlay) {
    MessageWindow *message;
    u8 selection;
    s16 index_offset;

    message = overlay->message;
    selection = message->choice_selection;
    index_offset = message->row - (message->choice_count - 1);
    overlay->head.child_state[WINDOW_CHOICE_CURSOR] = selection;

    init_cursor_display_object(&menu_choice_cursor_storage, &menu_choice_display_data, overlay, WINDOW_CHOICE_CURSOR,
                               index_offset, overlay->message->controller);
    overlay->handler = handle_wrapping_menu_cursor_input;
}
