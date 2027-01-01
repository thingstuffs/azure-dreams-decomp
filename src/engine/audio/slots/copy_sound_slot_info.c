#include "common.h"
#include "engine/audio/slots.h"
#include "engine/audio/bank_table.h"

/* Return -1 if the slot is free. For an occupied slot, copy 32 bytes from its source and return 0. */
s16 copy_sound_slot_info(s16 idx, u8 *dst) {
    u8 *src;
    u32 i;

    if (audio_bank_slots[idx].slot_id == SOUND_BANK_FREE) {
        return -1;
    }

    src = audio_bank_slots[idx].source;
    for (i = 0; i < 0x20; i++) {
        *dst++ = *src++;
    }
    return 0;
}
