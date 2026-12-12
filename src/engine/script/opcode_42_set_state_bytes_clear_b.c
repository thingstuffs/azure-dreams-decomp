#include "common.h"
#include "engine/message/state.h"
#include "engine/script.h"
#include "engine/message.h"

/* Opcode 0x2A: Timed choice menu with u8 options. */
void script_timed_choice_menu(MessageWindow *window) {
    u32 operand = (u32)window->cursor;
    u8 *cursor = window->cursor;

    operand = *(u8 *)operand;
    window->cursor = cursor + 1;
    window->choice_selection = 0;
    window->message_handler = wait_for_message_input_flag;
    window->choice_count = (u8)operand;
}
