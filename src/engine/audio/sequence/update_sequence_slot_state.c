#include "common.h"
#include "engine/audio/sequence.h"

/* 12-byte struct; entries in D_80086C00[8] */


/* Marks a playing slot as ended when all tracks are at their end, and returns its state. */
s16 update_sequence_slot_state(s16 entry_index)
{
    SoundSequenceSlot *entries = audio_sequence_slots;
    SoundSequenceSlot *entry = &entries[entry_index];

    if (entry->state == SEQUENCE_SLOT_PLAYS) {
        s32 next_state = get_sequence_play_state();
        if (next_state == SEQUENCE_SLOT_ENDED) {
            entry->state = next_state;
        }
    }
    return audio_sequence_slots[entry_index].state;
}
