#include "common.h"
#include "engine/message/state.h"
#include "engine/script.h"
#include "engine/message.h"

/* Opcode 0x2C: Wide choice menu with u8 options. */
void script_wide_choice_menu(MessageWindow *window) {
    window->choice_count = *window->cursor;
    window->cursor++;
    window->choice_selection = 0;
    window->message_handler = start_two_column_choice_wait;
}
