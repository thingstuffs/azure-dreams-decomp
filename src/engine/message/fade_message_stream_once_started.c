#include "common.h"


#include "engine/message.h"
#include "slus.h"

/* Once the voice stream is past starting, fade it out fast and go back to the message window update. */
void fade_message_stream_once_started(MessageWindow *window) {
    if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_STARTING) {
        fade_cd_and_resume_message(window);
    }
}
