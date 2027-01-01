#include "common.h"

#include "engine/message/state.h"
#include "engine/script.h"
#include "engine/message.h"

/* Opcode 0x19: Choice menu with u8 options; the answer goes to +0x27. */
void script_choice_menu(MessageWindow *window) {
    window->choice_count = *window->cursor;
    window->cursor++;
    window->choice_selection = 0;
    window->message_handler = start_single_column_choice_wait;
}
