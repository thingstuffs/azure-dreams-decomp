#include "shared/audio_commands.h"
#include "common.h"

#include "engine/message.h"
#include "engine/script.h"
#include "slus.h"
#include "engine/message/state.h"




/* Opcode 0x06: Voice wait: when gated, rewind while the sound status is nonzero; otherwise hand over to resume_message_after_stream_start once the status is 0x100, else send SD_Call(AUDIO_FADE_CD_FAST). */
void script_wait_voice_then_advance(MessageWindow *window) {
    s32 status;

    status = read_sound_mode_blocking_status(SOUND_KIND_STREAM);
    if (is_message_skip_inactive(window) != 0) {
        if (status != SOUND_STATUS_IDLE) {
            window->message_handler = 0;
            window->cursor--;
        }
    } else {
        if (status == SOUND_STATUS_STARTING) {
            window->message_handler = &resume_message_after_stream_start;
            return;
        }
        SD_Call(AUDIO_FADE_CD_FAST);
    }
}
