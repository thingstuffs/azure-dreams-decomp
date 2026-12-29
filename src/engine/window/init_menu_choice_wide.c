#include "common.h"
#include "engine/message.h"
#include "engine/window/choice_info.h"
#include "slus/window_choice_data.h"
#include "engine/window/cursor_init.h"
#include "engine/window/model.h"
#include "engine/window.h"

/* Copy the selection, offset the cursor by twice the first choice row and enable two-column input. */
void init_menu_choice_wide(WindowOverlayBody *overlay) {
    MessageWindow *message;
    s32 row_span;
    u8 marker;
    s32 position;
    s16 doubled_position;

    message = overlay->message;
    marker = message->choice_selection;
    position = message->row;
    row_span = ((message->choice_count + 1) >> 1) - 1;
    position = (s16)(position - row_span);
    doubled_position = position * 2;
    overlay->head.child_state[WINDOW_CHOICE_CURSOR] = marker;
    init_cursor_sprite_object(
        &menu_choice_cursor_storage,
        &menu_choice_display_data,
        overlay,
        WINDOW_CHOICE_CURSOR,
        doubled_position,
        overlay->message->controller);
    overlay->handler = handle_two_column_menu_input;
}
