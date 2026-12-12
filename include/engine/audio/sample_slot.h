#ifndef ENGINE_AUDIO_SAMPLE_SLOT_H
#define ENGINE_AUDIO_SAMPLE_SLOT_H
#include "engine/audio/bank_slot.h"

/* The raw upload takes a transfer word and copies it to both +4 and
 * +0x0C. Keep the signed address representation used by free_sound_slot. */
typedef struct S_8005AC68 {
    s16 marker;
    u8 pad02[2];
    s32 source_address;
    s32 sample_size;
    SoundSlotTransfer transfer;
} S_8005AC68;
typedef S_8005AC68 SoundSampleSlot;

extern SoundSampleSlot audio_bank_slots[16];
#endif
