#include "engine/message.h"
#include "slus.h"

/* Picks how the message waits next: until idle if the message's byte stops the CD stream, else by countdown. Waits
 * while a stream starts. */
void choose_message_wait_handler(MessageWindow *window) {
    MessageWindowHandler next_handler;

    if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_STARTING) {
        if (fade_or_stop_cd_by_message_mode(*window->cursor) != 0) {
            next_handler = start_message_countdown_when_stream_idle;
        } else {
            next_handler = start_message_countdown;
        }
        window->message_handler = next_handler;
    }
}
