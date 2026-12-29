#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/util.h"


/* Copies the left and right gain of a sequence slot to the output pointers. */
void get_sequence_slot_gains(short index, int unused, unsigned short *left_gain, unsigned short *right_gain)
{
    SoundSequenceSlot *base = audio_sequence_slots;
    SoundSequenceSlot *entry = &base[index];
    *left_gain = entry->left_gain;
    *right_gain = entry->right_gain;
}
