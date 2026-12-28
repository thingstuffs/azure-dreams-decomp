#include "common.h"

#include "engine/message.h"
#include "slus.h"

/* Unless the CD stream is starting, fades its sound out and resumes the window; else waits in
 * fade_message_stream_once_started. */
void wait_message_voice_start(MessageWindow *window) {
    if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_STARTING) {
        fade_cd_and_resume_message(window);
        return;
    }
    window->message_handler = &fade_message_stream_once_started;
}
