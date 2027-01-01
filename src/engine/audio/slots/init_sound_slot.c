#include "common.h"
#include "sdk/libsnd.h"
#include "engine/audio/transfer_cursor_data.h"
#include "engine/audio/slots.h"
#include "engine/util.h"
#include "engine/audio/bank_table.h"

/* Initializes a requested or free sound slot and returns its index. */
s32 init_sound_slot(VabHdr *sound, s16 requested_slot) {
    s16 slot_index;
    s32 result_index;
    SoundBankSlot *slot;

    sound_slot_transfer_cursor = 0;
    slot_index = 0;
    if (requested_slot == -1) {
        while (1) {
            if (audio_bank_slots[slot_index].slot_id == SOUND_BANK_FREE) {
                break;
            }
            slot_index++;
            if (slot_index >= SOUND_BANK_COUNT) {
                return -1;
            }
        }
    } else {
        slot_index = requested_slot;
        if (audio_bank_slots[slot_index].slot_id != SOUND_BANK_FREE) {
            release_sound_ram_block(audio_bank_slots[slot_index].transfer.spu_address);
        }
    }
    result_index = slot_index;
    slot = &audio_bank_slots[result_index];
    slot->slot_id = slot_index;
    slot->source = sound;
    slot->data_size = (sound->ps << VAB_TONE_BLOCK_SHIFT) + 0xA20;
    slot->transfer.body_size = sound->fsize - slot->data_size;
    slot->transfer.volume = sound->mvol;
    slot->transfer.pan = sound->pan;
    slot->transfer.spu_address = reserve_sound_ram_region(slot->transfer.body_size);
    if (slot->transfer.spu_address == -1) {
        return -1;
    }
    return result_index;
}
