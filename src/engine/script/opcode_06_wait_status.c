#include "shared/audio_commands.h"
#include "common.h"

#include "engine/message.h"
#include "engine/script.h"
#include "slus.h"
#include "engine/message/state.h"




/* Opcode 0x06: Voice wait: when gated, rewind while the sound status is nonzero; otherwise hand over to advance_message_when_voice_idle once the status is 0x100, else send SD_Call(AUDIO_FADE_CD_FAST). */
void script_wait_voice_then_advance(MessageWindow *window) {
    s32 status;

    status = read_sound_mode_blocking_status(SOUND_KIND_STREAM);
    if (check_state_or_global_flags(window) != 0) {
        if (status != SOUND_STATUS_IDLE) {
            window->message_handler = 0;
            window->cursor--;
        }
    } else {
        if (status == SOUND_STATUS_STARTING) {
            window->message_handler = &advance_message_when_voice_idle;
            return;
        }
        SD_Call(AUDIO_FADE_CD_FAST);
    }
}
