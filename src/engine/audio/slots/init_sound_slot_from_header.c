#include "common.h"
#include "sdk/libsnd.h"
#include "engine/audio/transfer_cursor_data.h"
#include "engine/audio/slots.h"
#include "engine/audio/bank_table.h"

/* Initializes a free or requested slot from the header and returns its index. */
s16 init_sound_slot_from_header(VabHdr *header, s16 requested_slot, u32 spu_addr)
{
    s16 slot;
    s32 reserved_address;
    s32 offset_blocks;
    SoundBankSlot *entry;
    VabHdr *header_fields;

    slot = 0;
    sound_slot_transfer_cursor = 0;
    header_fields = header;

    if (requested_slot == -1) {
        while (1) {
            if (audio_bank_slots[slot].slot_id == SOUND_BANK_FREE) {
                break;
            }
            slot++;
            if (slot >= SOUND_BANK_COUNT) {
                return -1;
            }
        }
    } else {
        SoundBankSlot *slots;
        SoundBankSlot *old_entry;

        slot = requested_slot;
        if (slot >= SOUND_BANK_COUNT) {
            return -1;
        }
        slots = audio_bank_slots;
        old_entry = &slots[slot];
        if (old_entry->slot_id != SOUND_BANK_FREE) {
            release_sound_ram_block(old_entry->transfer.spu_address);
        }
    }
    entry = &audio_bank_slots[slot];
    entry->slot_id = slot;
    entry->source = header;
    offset_blocks = header_fields->ps;
    entry->data_size = (offset_blocks << VAB_TONE_BLOCK_SHIFT) + 0xA20;
    entry->transfer.spu_address = spu_addr;
    entry->transfer.body_size = header_fields->fsize - entry->data_size;
    entry->transfer.volume = header_fields->mvol;
    entry->transfer.pan = header_fields->pan;

    reserved_address = (entry->transfer.spu_address = reserve_sound_ram_block(spu_addr, entry->transfer.body_size));
    if (reserved_address == -1) {
        return -1;
    }
    return slot;
}
