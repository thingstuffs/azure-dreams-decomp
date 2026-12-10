#include "common.h"
#include "m2c_compat.h"

#include "shared/runtime_dispatch.h"
#include "engine/script/vm.h"
#include "engine/message.h"

/* Opcode 0x38: Skip one operand byte. */
void script_skip_byte(MessageWindow *window) {
    window->cursor = window->cursor + 1;
}
