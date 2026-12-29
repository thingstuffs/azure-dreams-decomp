#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "engine/audio/slots.h"
#include "shared/audio_commands.h"

/* Frees a sound bank that is marked as loaded. For bank 0 a playing sequence is stopped first, which may start a
 * waiting selection, and the pending selection is cleared.
 */
void release_enabled_sound_channel(s16 channel) {
    SoundPlaybackState *status = &sound_playback_state;
    if (status->flags00 & (SOUND_BANK_LOADED << channel)) {
        if (channel == 0) {
            if (status->flags00 & SOUND_SEQUENCE_PLAYING) {
                handle_sequence_control_code(AUDIO_STOP_SEQUENCE);
                status->pending_selection = -1;
            }
        }
        free_sound_slot(channel);
        sound_playback_state.flags00 &= ~(SOUND_BANK_LOADED << channel);
    }
}
