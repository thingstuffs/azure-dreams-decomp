#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/util.h"
#include "slus/data.h"

/*
 * audio_sequence_slots contains eight twelve-byte entries. Reset updates the selected entry's left
 * gain, right gain and state.
 */
 /* size 0xC (12) */

extern s32 audio_sequence_active[4]; /* forced hi/lo access via size > 8 */

/* Resets sound driver state and restores the selected sequence slot to idle defaults. */
void sound_reset_sequence_slot_to_idle(s16 slot_index)
{
    SoundSequenceSlot *slots;
    int zero;

    audio_update_guard.value = 1;
    zero = 0;
    audio_sequence_active[0] = zero;
    reset_sequence_track_state();
    audio_reset_sequence_tracks_and_channels();
    slots = audio_sequence_slots;
    slots[slot_index].right_gain = 0x7F;
    slots[slot_index].left_gain = 0x7F;
    slots[slot_index].state = 2;
    audio_update_guard.value = 0;
}
