#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/util.h"
#include "slus/data.h"

/* Resets a sound sequence slot to its free/default state. */
void sound_free_sequence_slot(s32 slot_id)
{
    s16 slot_index;

    audio_update_guard = 1;
    reset_sequence_track_state();
    audio_reset_sequence_tracks_and_channels();
    slot_index = slot_id;

    audio_sequence_slots[slot_index].sequence_id = -1;
    audio_sequence_slots[slot_index].state = SEQUENCE_SLOT_FREE;
    audio_sequence_slots[slot_index].right_gain = 0x7F;
    audio_sequence_slots[slot_index].left_gain = 0x7F;

    audio_update_guard = 0;
}
