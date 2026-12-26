#include "common.h"

#include "engine/message.h"
#include "slus.h"

/* Sets the next handler on status 0x100; otherwise runs the fallback handler. */
void wait_message_voice_busy(MessageWindow *window) {
    if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_STARTING) {
        play_message_advance_sound(window);
        return;
    }
    window->message_handler = &wait_message_voice_idle;
}
