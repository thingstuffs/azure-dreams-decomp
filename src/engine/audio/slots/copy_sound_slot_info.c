#include "common.h"
#include "engine/audio/slots.h"
#include "engine/audio/bank_slot.h"

extern SoundBankSlot audio_bank_slots[];

/* Copies an entry's 32-byte block to dst and returns 0, or returns -1 for an invalid slot. */
s16 copy_sound_slot_info(s16 idx, u8 *dst) {
    u8 *src;
    u32 i;

    if (audio_bank_slots[idx].marker == -1) {
        return -1;
    }

    src = audio_bank_slots[idx].source;
    for (i = 0; i < 0x20; i++) {
        *dst++ = *src++;
    }
    return 0;
}
