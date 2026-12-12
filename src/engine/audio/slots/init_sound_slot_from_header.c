#include "common.h"
#include "sdk/libsnd.h"
#include "engine/audio/transfer_cursor_data.h"
#include "engine/audio/slots.h"
#include "engine/audio/bank_table.h"

/* Initializes a free or requested slot from the header and returns its index. */
s32 init_sound_slot_from_header(VabHdr *header, s16 requested_slot, u32 spu_addr)
{
    s16 slot;
    s32 result;
    s16 raw_slot;
    s32 offset_blocks;
    SoundBankSlot *entry;
    VabHdr *header_fields;

    slot = 0;
    sound_slot_transfer_cursor.value = 0;
    raw_slot = requested_slot;
    header_fields = header;

    if (requested_slot == -1) {
        while (1) {
            if (audio_bank_slots[slot].marker == -1) {
                break;
            }
            slot = slot + 1;
            if (slot >= 16) {
                return -1;
            }
        }
    } else {
        SoundBankSlot *slots;
        SoundBankSlot *old_entry;

        slot = raw_slot;
        if (slot >= 16) {
            return -1;
        }
        slots = audio_bank_slots;
        old_entry = &slots[slot];
        if (old_entry->marker != -1) {
            release_sound_ram_block(old_entry->transfer.spu_address);
        }
    }
    entry = &audio_bank_slots[slot];
    entry->marker = (s16)slot;
    entry->source = header;
    offset_blocks = header_fields->ps;
    entry->header_size = (offset_blocks << 9) + 0xA20;
    entry->transfer.spu_address = spu_addr;
    entry->transfer.body_size = header_fields->fsize - entry->header_size;
    entry->transfer.volume = header_fields->mvol;
    entry->transfer.pan = header_fields->pan;

    result = (entry->transfer.spu_address = reserve_sound_ram_block(spu_addr, entry->transfer.body_size));
    if (result == -1) {
        return -1;
    }
    return slot;
}
