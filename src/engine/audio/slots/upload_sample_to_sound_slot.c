#include "common.h"
#include "engine/audio/transfer_cursor_data.h"
#include "engine/audio/slots.h"
#include "engine/audio/spu.h"
#include "engine/audio/sample_slot.h"

/* Reserves a sound slot and transfers sample data to the requested sound RAM address. */
s32 upload_sample_to_sound_slot(s32 src_addr, s32 sound_addr, s32 size, s16 requested_slot)
{
    s16 slot_id;
    s16 selected_slot;
    s32 slot_index;
    SoundSampleSlot *slot;
    s32 reserved_addr;

    sound_slot_transfer_cursor.value = 0;
    slot_id = 0;
    selected_slot = requested_slot;
    if (selected_slot == -1) {
        while (1) {
            if (audio_bank_slots[slot_id].marker == -1) {
                break;
            }
            slot_id = slot_id + 1;
            if (slot_id >= 16) {
                return -1;
            }
        }
    } else {
        slot_id = selected_slot;
        if (audio_bank_slots[slot_id].marker != -1) {
            release_sound_ram_block(audio_bank_slots[slot_id].transfer.spu_address);
        }
    }
    slot_index = slot_id;
    slot = &audio_bank_slots[slot_index];
    slot->transfer.body_size = size;
    slot->marker = slot_id;
    slot->source_address = src_addr;
    slot->sample_size = size;
    slot->transfer.volume = 0x7F;
    slot->transfer.pan = 0x40;
    slot->transfer.spu_address = sound_addr;
    reserved_addr = reserve_sound_ram_block(sound_addr, slot->transfer.body_size);
    slot->transfer.spu_address = reserved_addr;
    if (reserved_addr == -1) {
        return -1;
    }
    sound_addr = SpuSetTransferStartAddr(reserved_addr);
    size = write_spu_transfer_data(src_addr, slot->transfer.body_size);
    if (size != slot->transfer.body_size) {
        return -1;
    }
    slot->transfer.body_address = src_addr;
    slot->transfer.spu_address = sound_addr;
    return slot_index;
}
