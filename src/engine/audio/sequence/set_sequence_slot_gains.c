#include "common.h"
#include "engine/audio/sequence.h"


/* Stores a sequence slot's left and right gain, then recomputes the volumes of all sequence voices. */
void set_sequence_slot_gains(s16 index, s32 left_gain, s32 right_gain)
{
    SoundSequenceSlot *entries = audio_sequence_slots;
    SoundSequenceSlot *entry = entries + index;
    entry->left_gain = left_gain & 0x7F;
    entry->right_gain = right_gain & 0x7F;
    audio_refresh_sequence_voice_volumes();
}
