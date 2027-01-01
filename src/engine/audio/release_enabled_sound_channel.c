#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "engine/audio/slots.h"
#include "shared/audio_commands.h"
#include "engine/audio/data.h"

/* Frees a sound bank that is marked as loaded. For bank 0 a playing sequence is stopped first, which may start a
 * waiting selection, and the pending selection is cleared.
 */
void release_enabled_sound_channel(s16 bank_slot) {
    SoundPlaybackState *status = &sound_playback_state;
    if (status->playback_flags & (SOUND_BANK_LOADED << bank_slot)) {
        if (bank_slot == AUDIO_BANK_SEQUENCE) {
            if (status->playback_flags & SOUND_SEQUENCE_PLAYING) {
                handle_sequence_control_code(AUDIO_STOP_SEQUENCE);
                status->pending_selection = SOUND_SELECTION_NONE;
            }
        }
        free_sound_slot(bank_slot);
        sound_playback_state.playback_flags &= ~(SOUND_BANK_LOADED << bank_slot);
    }
}
