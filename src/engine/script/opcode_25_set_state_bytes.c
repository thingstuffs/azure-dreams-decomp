#include "common.h"

#include "engine/message/state.h"
#include "engine/script.h"
#include "engine/message.h"

/* Opcode 0x19: Choice menu with u8 options; the answer goes to +0x27. */
void script_choice_menu(MessageWindow *window) {
    u32 operand = (u32)window->cursor;
    u32 read_addr = operand;

    operand = *(u8 *)operand;
    window->cursor = (u8 *)(read_addr + 1);
    window->choice_selection = 0;
    window->message_handler = wait_for_message_confirm_flag;
    window->choice_count = (u8)operand;
}
