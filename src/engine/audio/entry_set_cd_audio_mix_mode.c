#include "engine/audio/commands.h"
#include "common.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"

/* Dispatches an audio action by its low byte, preserving the low 16 bits for volume updates. */
void dispatch_audio_mix_action(s32 action) {
    u16 action_value = action;
    action &= 0xFF;
    if (action != 3) {
        if (action >= 4) {
            if (action != 4) {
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
