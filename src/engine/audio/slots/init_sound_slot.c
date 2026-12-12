#include "common.h"
#include "sdk/libsnd.h"
#include "engine/audio/transfer_cursor_data.h"
#include "engine/audio/slots.h"
#include "engine/util.h"
#include "engine/audio/bank_table.h"

/* Initializes a requested or free sound slot and returns its index. */
s32 init_sound_slot(VabHdr *sound, s16 requested_slot)
{
    s16 slot_index;
    s16 selected_slot;
    s32 result_index;
    SoundBankSlot *slot;

    sound_slot_transfer_cursor.value = 0;
    slot_index = 0;
    selected_slot = requested_slot;
    if (selected_slot == -1) {
        while (1) {
            if (audio_bank_slots[slot_index].marker == -1) {
                break;
            }
            slot_index++;
            if (slot_index >= 16) {
                return -1;
            }
        }
    } else {
        slot_index = selected_slot;
        if (audio_bank_slots[slot_index].marker != -1) {
            release_sound_ram_block(audio_bank_slots[slot_index].transfer.spu_address);
        }
    }
    result_index = slot_index;
    slot = &audio_bank_slots[result_index];
    slot->marker = slot_index;
    slot->source = sound;
    slot->header_size = (sound->ps << 9) + 0xA20;
    slot->transfer.body_size = sound->fsize - slot->header_size;
    slot->transfer.volume = sound->mvol;
    slot->transfer.pan = sound->pan;
    slot->transfer.spu_address = reserve_sound_ram_region(slot->transfer.body_size);
    if (slot->transfer.spu_address == -1) {
        return -1;
    }
    return result_index;
}
