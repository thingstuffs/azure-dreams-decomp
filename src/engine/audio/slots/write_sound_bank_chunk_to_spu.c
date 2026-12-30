#include "common.h"
#include "engine/audio/transfer_cursor_data.h"

#include "engine/audio/slots.h"
#include "engine/audio/spu.h"
#include "engine/audio/bank_table.h"

/* Writes the next chunk of a bank's body to sound RAM. Returns the slot id once complete, -2 if more remains, -1 on
 * failure. */
s32 write_sound_bank_chunk_to_spu(void *body_chunk, u32 write_size, s16 entry_id)
{
    s32 new_cursor;
    s32 end;
    SoundBankSlot *base;
    SoundBankSlot *entry;
    u32 remaining;

    base = audio_bank_slots;
    entry = &base[entry_id];

    if (entry->slot_id != entry_id) {
        return -1;
    }

    SpuSetTransferStartAddr(entry->transfer.spu_address + sound_slot_transfer_cursor);

    remaining = entry->transfer.body_size - sound_slot_transfer_cursor;
    if (remaining < write_size) {
        write_size = remaining;
    }

    if (SpuWrite(body_chunk, write_size) != write_size) {
        return -1;
    }

    new_cursor = sound_slot_transfer_cursor + write_size;
    end = entry->transfer.body_size;
    sound_slot_transfer_cursor = new_cursor;
    if (new_cursor >= end) {
        return entry_id;
    }
    return -2;
}
