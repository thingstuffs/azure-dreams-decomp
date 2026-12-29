#include "common.h"

#include "engine/script/vm.h"


/* Opcode 0x1A: Jump through the inline table of 32-bit addresses indexed by the choice answer. */
void script_jump_by_choice(MessageWindow *window) {
    window->cursor = read_script_address(window->cursor + window->choice_selection * SCRIPT_CHOICE_ADDRESS_BYTES);
}
