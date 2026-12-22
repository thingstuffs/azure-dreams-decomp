#ifndef ENGINE_AUDIO_BANK_SLOT_H
#define ENGINE_AUDIO_BANK_SLOT_H
#include "common.h"

/* The bank loader and the raw sample writer both use this tail at +0x0C.
 * The SPU transfer interface stores its source in main memory and its destination in sound RAM. */
typedef struct SoundSlotTransfer {
    void *body_address;
    s32 spu_address;
    s32 body_size;
    u8 volume;
    u8 preset19;  /* Both preset bytes are initialized to 0x7F. */
    u8 preset1A;
    u8 pan;
} SoundSlotTransfer;

/* The bank initializers save the VAB pointer and the offset to its samples.
 * The directory readers and the volume helpers index these 0x1C-byte slots. */
typedef struct S_80086A40 {
    s16 marker;
    u8 pad02[2];
    void *source;
    s32 header_size;
    SoundSlotTransfer transfer;
} S_80086A40;
typedef S_80086A40 SoundBankSlot;

#endif
