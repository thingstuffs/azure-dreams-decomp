#ifndef ENGINE_AUDIO_SAMPLE_SLOT_H
#define ENGINE_AUDIO_SAMPLE_SLOT_H
#include "engine/audio/bank_slot.h"

/* The raw upload records its sample pointer both at +4 and at +0x0C. */
typedef struct S_8005AC68 {
    s16 marker;
    u8 pad02[2];
    void *source;
    s32 sample_size;
    SoundSlotTransfer transfer;
} S_8005AC68;
typedef S_8005AC68 SoundSampleSlot;

extern SoundSampleSlot audio_bank_slots[16];
#endif
