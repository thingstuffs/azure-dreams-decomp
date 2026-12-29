#include "common.h"
#include "engine/message/state.h"
#include "engine/script.h"
#include "engine/message.h"

/* Opcode 0x2A: Timed choice menu with u8 options. */
void script_timed_choice_menu(MessageWindow *window) {
    window->choice_count = *window->cursor;
    window->cursor++;
    window->choice_selection = 0;
    window->message_handler = wait_for_message_input_flag;
}
