#include "engine/audio.h"
#include "shared/sound_state.h"
#include "common.h"

/* Dispatches a status transition or queues a packed selection for playback. */
#include "engine/audio/commands.h"
#include "shared/audio_commands.h"

void dispatch_audio_command(s32 code)
{
    s32 packed_code = code;
    u8 control;
    SoundPlaybackState *state;
    s32 low_byte;

    code &= 0xF000;
    switch (code) {
    case 0:
    case 0x8000:
    case 0x9000:
        state = &sound_playback_state;
        low_byte = packed_code & 0xFF;

        state->pending_selection = low_byte;
        code = packed_code & 0xF000;
        if (code != 0) {
            state->pending_selection = low_byte | code;
        }
        if (sound_playback_state.flags00 & SOUND_SEQUENCE_PLAYING) {
            begin_sound_task_fade_out(AUDIO_FADE_SEQUENCE_FAST, &sound_sequence_task);
            return;
        }
        start_pending_selection();
        return;
    case 0x1000:
        control = AUDIO_STOP_SEQUENCE;
        break;
    case 0x2000:
        control = AUDIO_PAUSE_SEQUENCE;
        break;
    case 0x4000:
        control = AUDIO_RESUME_SEQUENCE;
        break;
    default:
        return;
    }
    handle_sequence_control_code(control);
}
