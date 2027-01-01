#include "engine/message.h"
#include "slus.h"

/* Start the message countdown when the CD stream is idle. */
void start_message_countdown_when_stream_idle(MessageWindow *window) {
    if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) == SOUND_STATUS_IDLE) {
        start_message_countdown(window);
    }
}
