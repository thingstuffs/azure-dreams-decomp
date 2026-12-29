#include "common.h"

#include "slus.h"
#include "engine/message.h"
#include "shared/audio_commands.h"


/* Once the CD stream is no longer starting, fades its sound out fast and returns the window to
 * update_message_window. */
void resume_message_after_stream_start(MessageWindow *window) {
    if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_STARTING) {
        SD_Call(AUDIO_FADE_CD_FAST);
        window->message_handler = &update_message_window;
    }
}
