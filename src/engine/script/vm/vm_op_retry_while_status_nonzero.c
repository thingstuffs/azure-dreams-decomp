#include "common.h"
#include "m2c_compat.h"

#include "engine/script/vm.h"
#include "engine/message.h"
#include "slus.h"

/* Opcode 0x56: Wait while the sound status is nonzero. */
void script_wait_sound_idle(MessageWindow *window) {
    if (read_sound_mode_blocking_status(4) != 0) {
        window->message_handler = 0;
        window->cursor = window->cursor - 1;
    }
}
