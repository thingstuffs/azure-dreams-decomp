#include "common.h"

#include "engine/script/vm.h"
#include "engine/message.h"
#include "slus.h"

/* Opcode 0x56: Wait while the sound status is nonzero. */
void script_wait_sound_idle(MessageWindow *window) {
    if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_IDLE) {
        window->message_handler = NULL;
        window->cursor--;
    }
}
