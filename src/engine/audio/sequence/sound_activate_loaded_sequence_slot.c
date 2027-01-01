#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/audio/data.h"
#include "slus/data.h"

/* Activates an occupied slot with the requested sub-id and mode. */
void sound_activate_loaded_sequence_slot(s16 slot_index, u8 start_playing, s16 sub_id) {
    if (slot_index != -1) {
        audio_reset_sequence_tracks_and_channels();
        if (audio_sequence_slots[slot_index].bank_slot != SEQUENCE_BANK_SLOT_FREE) {
            audio_current_bank_slot = audio_sequence_slots[slot_index].bank_slot;
            audio_active_sequence_sub_id = sub_id;
            audio_sequence_stream_limit = SEQUENCE_MARKER_SCAN_LIMIT;
            audio_sequence_data_base = audio_sequence_slots[slot_index].sequence_start;
            init_audio_sequence_tracks();
            if (!(start_playing & 0xFF)) {
                audio_sequence_active[0] = 0;
                audio_update_guard = AUDIO_UPDATE_BUSY;
                audio_sequence_slots[slot_index].state = SEQUENCE_SLOT_PAUSED;
            } else {
                audio_sequence_active[0] = 1;
                audio_update_guard = AUDIO_UPDATE_IDLE;
                audio_sequence_slots[slot_index].state = SEQUENCE_SLOT_PLAYS;
            }
        }
    }
}
