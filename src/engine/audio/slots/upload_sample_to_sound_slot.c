#include "common.h"
#include "engine/audio/transfer_cursor_data.h"
#include "engine/audio/slots.h"
#include "engine/audio/spu.h"
#include "engine/audio/bank_table.h"
#include "engine/audio/sequence.h"

/* Reserves a sound slot and transfers sample data to the requested sound RAM address. */
s32 upload_sample_to_sound_slot(void *samples, s32 sound_addr, s32 size, s16 requested_slot) {
    s16 slot_id;
    s32 slot_index;
    SoundBankSlot *slot;
    s32 reserved_addr;

    sound_slot_transfer_cursor = 0;
    slot_id = 0;
    if (requested_slot == -1) {
        while (1) {
            if (audio_bank_slots[slot_id].slot_id == SOUND_BANK_FREE) {
                break;
            }
            slot_id++;
            if (slot_id >= SOUND_BANK_COUNT) {
                return -1;
            }
        }
    } else {
        slot_id = requested_slot;
        if (audio_bank_slots[slot_id].slot_id != SOUND_BANK_FREE) {
            release_sound_ram_block(audio_bank_slots[slot_id].transfer.spu_address);
        }
    }
    slot_index = slot_id;
    slot = &audio_bank_slots[slot_index];
    slot->transfer.body_size = size;
    slot->slot_id = slot_id;
    slot->source = samples;
    slot->data_size = size;
    slot->transfer.volume = AUDIO_LEVEL_MAX;
    slot->transfer.pan = AUDIO_PAN_CENTER;
    slot->transfer.spu_address = sound_addr;
    reserved_addr = reserve_sound_ram_block(sound_addr, slot->transfer.body_size);
    slot->transfer.spu_address = reserved_addr;
    if (reserved_addr == -1) {
        return -1;
    }
    sound_addr = SpuSetTransferStartAddr(reserved_addr);
    size = SpuWrite(samples, slot->transfer.body_size);
    if (size != slot->transfer.body_size) {
        return -1;
    }
    slot->transfer.body_address = samples;
    slot->transfer.spu_address = sound_addr;
    return slot_index;
}
