#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/audio/data.h"
#include "slus/data.h"

/*
 * audio_sequence_slots contains eight twelve-byte entries. Activation reads the entry's sequence ID
 * and data address.
 */
 /* size 0xC (12) */


/* Activates an occupied slot with the requested sub-id and mode. */
void sound_activate_loaded_sequence_slot(s16 slot_index, u8 mode, s16 sub_id)
{
    if (slot_index != -1) {
        audio_reset_sequence_tracks_and_channels();
        if (audio_sequence_slots[slot_index].sequence_id != -1) {
            audio_current_bank_slot = audio_sequence_slots[slot_index].sequence_id;
            audio_active_sequence_sub_id = sub_id;
            audio_sequence_stream_limit = 0x10000;
            audio_sequence_data_base = audio_sequence_slots[slot_index].data;
            initialize_audio_sequence_tracks();
            if (!(mode & 0xFF)) {
                audio_sequence_active[0] = 0;
                audio_update_guard = 1;
                audio_sequence_slots[slot_index].state = SEQUENCE_SLOT_PAUSED;
            } else {
                audio_sequence_active[0] = 1;
                audio_update_guard = 0;
                audio_sequence_slots[slot_index].state = SEQUENCE_SLOT_PLAYS;
            }
        }
    }
}
