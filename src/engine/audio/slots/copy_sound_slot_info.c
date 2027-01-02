#include "common.h"
#include "engine/audio/slots.h"
#include "engine/audio/bank_table.h"
#include "sdk/libsnd.h"

/* Return -1 if the slot is free. For an occupied slot, copy the bank header byte by byte and return 0. */
s16 copy_sound_slot_info(s16 idx, VabHdr *header) {
    u8 *src;
    /* BYTES: One assignment of the whole header copies words. */
    u8 *dst = (u8 *)header;
    u32 i;

    if (audio_bank_slots[idx].slot_id == SOUND_BANK_FREE) {
        return -1;
    }

    src = audio_bank_slots[idx].source;
    for (i = 0; i < sizeof(VabHdr); i++) {
        *dst++ = *src++;
    }
    return 0;
}
