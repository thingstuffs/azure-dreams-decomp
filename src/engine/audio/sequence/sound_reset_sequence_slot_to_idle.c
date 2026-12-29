#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/audio/data.h"
#include "engine/util.h"
#include "slus/data.h"


/* Stop sequence updates, reset tracks and channels, and leave the slot loaded at full gain. */
void sound_reset_sequence_slot_to_idle(s16 slot_index)
{
    SoundSequenceSlot *slots;

    audio_update_guard = AUDIO_UPDATE_BUSY;
    audio_sequence_active[0] = 0;
    reset_sequence_track_state();
    audio_reset_sequence_tracks_and_channels();
    slots = audio_sequence_slots;
    slots[slot_index].right_gain = AUDIO_GAIN_FULL;
    slots[slot_index].left_gain = AUDIO_GAIN_FULL;
    slots[slot_index].state = SEQUENCE_SLOT_LOADED;
    audio_update_guard = AUDIO_UPDATE_IDLE;
}
