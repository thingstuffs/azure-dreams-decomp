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
 * A raw upload records its sample pointer both at +4 and at +0x0C.
 * The directory readers and the volume helpers index these 0x1C-byte slots. */
typedef struct SoundBankSlot {
    s16 slot_id;
    u8 pad02[2];
    void *source;
    s32 data_size; /* size of the bank header before its samples, or of a raw sample */
    SoundSlotTransfer transfer;
} SoundBankSlot;

/* SoundBankSlot.slot_id distinguishes a free bank record from an occupied one. */
enum SoundBankSlotId {
    SOUND_BANK_FREE = -1, /* Mark the bank record unused so a loader can claim it */
};

/* A sound bank reference is a slot index or a marker for no assigned bank. */
enum AudioBankReference {
    AUDIO_BANK_NONE = -1, /* Mark a bank reference as unassigned so voice setup skips the lookup */
};

#endif
