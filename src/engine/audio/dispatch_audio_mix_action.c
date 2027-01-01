#include "engine/audio/commands.h"
#include "common.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"
#include "shared/audio_commands.h"

/* Dispatches an audio action by its low byte: 1 mono mix, 2 stereo mix, 3 resets the CD stream state, 4 keys off the
 * voices and resets the reverb; 0 and values above 4 do nothing. */
void dispatch_audio_mix_action(s32 action) {
    u16 action_value = action;
    switch (action_value & 0xFF) {
    case AUDIO_SET_MONO:
    case AUDIO_SET_STEREO:
        set_cd_audio_mix_mode(action_value);
        break;
    case AUDIO_RESET_CD_STREAM:
        reset_cd_stream_positions_and_mix();
        break;
    case AUDIO_RESET_VOICES_AND_REVERB:
        key_off_voices_and_reset_reverb();
        break;
    }
}
