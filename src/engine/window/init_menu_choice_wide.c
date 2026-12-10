#include "engine/window/cursor_source.h"
#include "common.h"
#include "engine/message.h"
#include "engine/window/choice_info.h"
#include "slus/window_choice_data.h"
#include "engine/window/cursor_init.h"
#include "records/Rec_D_80081FDC.h"

/* Copies the marker, applies the position offset, and installs the next callback. */
void init_menu_choice_wide(WindowOverlayBody *state) {
    MessageWindow *message;
    s32 center_offset;
    u8 marker;
    s32 position;
    s16 doubled_position;

    message = state->message;
    marker = message->choice_selection;
    position = message->row;
    center_offset = ((message->choice_count + 1) >> 1) - 1;
    position = (s16)(position - center_offset);
    doubled_position = (s16) (position * 2);
    state->cursor_index = marker;
    init_cursor_sprite_object(
        &menu_choice_cursor_storage,
        &menu_choice_display_data,
        &state->source,
        1,
        doubled_position,
        state->message->controller);
    state->handler = handle_two_column_menu_input;
}
