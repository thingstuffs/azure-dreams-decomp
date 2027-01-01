#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio/staging_destinations_data.h"
#include "engine/audio.h"
#include "engine/audio/data.h"
#include "engine/audio/slots.h"
#include "slus.h"

/* Loads a staged sound bank into its slot, first the header, then the sample body, and marks the slot as loaded.
 * On failure an error code with the slot number goes to identity_int, which only returns it. */
void sound_load_pending_bank_slot(s16 entry_id) {
    s32 entry_index = entry_id;
    s32 index_or_error;
    index_or_error = entry_index;
    if (init_sound_slot_from_header(audio_staging_destinations[index_or_error], index_or_error,
                                    audio_staging_spu_offsets[index_or_error]) == -1) {
        index_or_error = 0x01010000;
        identity_int(((entry_index << 8) & 0xFF00) | index_or_error);
    } else if (transfer_sound_slot_body_to_spu(audio_bank_owner_payloads[index_or_error], entry_id) == -1) {
        release_enabled_sound_channel(entry_id);
        index_or_error = 0x01020000;
        identity_int(((entry_index << 8) & 0xFF00) | index_or_error);
    } else {
        sound_check_or_wait_for_spu_transfer(1);
        sound_playback_state.playback_flags |= (SOUND_BANK_LOADED << entry_index);
    }
}
