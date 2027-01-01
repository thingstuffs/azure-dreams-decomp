#include "engine/message.h"
#include "slus.h"

/* Defer the choice while the CD stream starts. Otherwise wait for idle on a stop request or start the countdown. */
MessageWindowHandler select_message_wait_handler(MessageWindow *window) {
    if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_STARTING) {
        if (fade_or_stop_cd_by_message_mode(*window->cursor) != 0) {
            return start_message_countdown_when_stream_idle;
        }
        return start_message_countdown;
    }
    return choose_message_wait_handler;
}
