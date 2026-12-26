#include "common.h"

#include "slus.h"
#include "engine/message.h"
#include "shared/audio_commands.h"


/* Triggers action 0xB4 and selects update_message_window when the status is not 0x100. */
void advance_message_when_voice_idle(MessageWindow *window) {
    if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_STARTING) {
        SD_Call(AUDIO_FADE_CD_FAST);
        window->message_handler = &update_message_window;
    }
}
