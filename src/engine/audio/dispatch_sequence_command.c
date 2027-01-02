#include "engine/audio.h"
#include "shared/sound_state.h"
#include "common.h"

/* Dispatches a status transition or queues a packed selection for playback. */
#include "engine/audio/commands.h"
#include "shared/audio_commands.h"

void dispatch_sequence_command(s32 code) {
    u16 packed_code = code;
    u8 control;
    SoundPlaybackState *state;
    s32 low_byte;
    s32 operation;

    switch (packed_code & AUDIO_OPERATION_MASK) {
    case AUDIO_OP_PLAY:
    case AUDIO_OP_FADE_IN_SLOW:
    case AUDIO_OP_FADE_IN_FAST:
        state = &sound_playback_state;
        low_byte = packed_code & 0xFF;

        state->pending_selection = low_byte;
        operation = packed_code & AUDIO_OPERATION_MASK;
        if (operation != AUDIO_OP_PLAY) {
            state->pending_selection = low_byte | operation;
        }
        if (sound_playback_state.playback_flags & SOUND_SEQUENCE_PLAYING) {
            begin_sound_task_fade_out(AUDIO_FADE_SEQUENCE_FAST, &sound_sequence_task);
            return;
        }
        start_pending_selection();
        return;
    case AUDIO_OP_STOP:
        control = AUDIO_STOP_SEQUENCE;
        break;
    case AUDIO_OP_PAUSE:
        control = AUDIO_PAUSE_SEQUENCE;
        break;
    case AUDIO_OP_RESUME:
        control = AUDIO_RESUME_SEQUENCE;
        break;
    default:
        return;
    }
    handle_sequence_control_code(control);
}
