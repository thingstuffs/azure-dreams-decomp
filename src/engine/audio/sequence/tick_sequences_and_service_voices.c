#include "common.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/audio/data.h"

/* Tick the tracks only while sequence playback is active. */
void tick_enabled_sequence_tracks(void) {
    if (audio_sequence_active[0]) {
        audio_tick_sequence_tracks();
    }
}

/* Sound timer event: ticks the sequence tracks and, every 11th time, updates voice modulation. Guarded against
 * reentry. */
long long tick_sequences_and_service_voices(void) {
    if ((audio_timer_update_enabled.sequence_and_voice_updates_enabled != 0) &&
        (audio_update_guard == AUDIO_UPDATE_IDLE)) {
        audio_update_guard = AUDIO_UPDATE_BUSY;
        tick_enabled_sequence_tracks();
        if (audio_maintenance_ticks.ticks >= 11) {
            sound_update_voice_modulation_slots();
            key_off_finished_sound_voices();
            audio_maintenance_ticks.ticks = 0;
        }
        audio_update_guard = AUDIO_UPDATE_IDLE;
        audio_maintenance_ticks.ticks += 1;
    }
}
