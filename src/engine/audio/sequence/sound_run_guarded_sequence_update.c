#include "common.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/audio_sequence_state_data.h"
#include "slus/data.h"
#include "engine/audio/data.h"


/* Timer step of the sound: advances the sequence tracks, more times at division 480, and updates the voices. Guarded
 * against reentry. */
void sound_run_guarded_sequence_update(void) {
    if (audio_update_guard == 0) {
        audio_update_guard = 1;
        if (audio_sequence_active[0] != 0) {
            if (audio_sequence_timing_division == 0x1E0) {
                tick_enabled_sequence_tracks();
                tick_enabled_sequence_tracks();
                tick_enabled_sequence_tracks();
                tick_enabled_sequence_tracks();
                tick_enabled_sequence_tracks();
                tick_enabled_sequence_tracks();
            }
            tick_enabled_sequence_tracks();
            tick_enabled_sequence_tracks();
            tick_enabled_sequence_tracks();
            tick_enabled_sequence_tracks();
        }
        sound_update_voice_modulation_slots();
        key_off_finished_sound_voices();
        audio_update_guard = 0;
    }
}
