#include "common.h"
#include "engine/message.h"
#include "engine/window/choice_info.h"
#include "slus/window_choice_data.h"
#include "engine/window.h"

/* Initializes the object from its linked message window and sets a 90-tick delay and next callback. */
void init_menu_choice_timed(WindowOverlayBody *overlay) {
    s16 first_row;

    first_row = overlay->message->row - (overlay->message->choice_count - 1);
    overlay->head.child_state[WINDOW_CHOICE_CURSOR] = overlay->message->choice_selection;
    init_cursor_color_object(&menu_choice_cursor_storage, &menu_choice_display_data, overlay, WINDOW_CHOICE_CURSOR,
                             first_row, overlay->message->controller);
    overlay->countdown = 90;
    overlay->handler = update_menu_choice_timed;
}
