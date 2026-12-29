#include "engine/audio/commands.h"
#include "common.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"
#include "shared/audio_commands.h"

/* Dispatches an audio action by its low byte: 1 mono mix, 2 stereo mix, 3 resets the CD stream state, 4 keys off the
 * voices and resets the reverb; 0 and values above 4 do nothing. */
void dispatch_audio_mix_action(s32 action) {
    u16 action_value = action;
    action &= 0xFF;
    if (action != AUDIO_RESET_CD_STREAM) {
        if (action >= AUDIO_RESET_VOICES_AND_REVERB) {
            if (action != AUDIO_RESET_VOICES_AND_REVERB) {
                return;
            }
        } else {
            if (action == 0) {
                return;
            }
            set_cd_audio_mix_mode(action_value & 0xFFFF);
            return;
        }
    } else {
        reset_cd_stream_positions_and_mix();
        return;
    }
    key_off_voices_and_reset_reverb();
}
