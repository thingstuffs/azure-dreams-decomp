#include "common.h"
#include "engine/audio/slots.h"
#include "engine/audio/bank_slot.h"

extern SoundBankSlot audio_bank_slots[];

/* Copies an entry's 32-byte block to dst and returns 0, or returns -1 for an invalid slot. */
s16 copy_sound_slot_info(s16 idx, u8 *dst) {
    SoundBankSlot *table;
    SoundBankSlot *entry;
    u8 *src;
    u32 bytes_copied;

    table = audio_bank_slots;
    entry = &table[idx];
    if (entry->marker == -1) {
        return -1;
    }

    src = entry->source;
    bytes_copied = 0;
    do {
        *dst = *src;
        src++;
        bytes_copied++;
        dst++;
    } while (bytes_copied < 0x20);

    return 0;
}
