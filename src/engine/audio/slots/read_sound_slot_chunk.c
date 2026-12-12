#include "common.h"
#include "engine/audio/transfer_cursor_data.h"

#include "engine/audio/slots.h"
#include "engine/audio/spu.h"
#include "engine/audio/bank_table.h"

/* Reads a bounded chunk from the selected entry and advances its cursor. */
s32 read_sound_slot_chunk(s32 dest, u32 read_size, s16 entry_id)
{
    SoundBankSlot *base;
    SoundBankSlot *entry;
    u32 remaining;

    base = audio_bank_slots;
    entry = &base[entry_id];

    if (entry->marker != entry_id) {
        return -1;
    }

    SpuSetTransferStartAddr(entry->transfer.spu_address + sound_slot_transfer_cursor.value);

    remaining = entry->transfer.body_size - sound_slot_transfer_cursor.value;
    if (remaining < read_size) {
        read_size = remaining;
    }

    if (write_spu_transfer_data(dest, read_size) != read_size) {
        return -1;
    }

    {
        s32 new_cursor;
        s32 end;
        new_cursor = sound_slot_transfer_cursor.value + read_size;
        end = entry->transfer.body_size;
        sound_slot_transfer_cursor.value = new_cursor;
        if (new_cursor >= end) {
            return entry_id;
        }
        return -2;
    }
}
