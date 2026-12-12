#include "common.h"

#include "engine/audio/slots.h"
#include "engine/audio/spu.h"
#include "engine/audio/bank_slot.h"

extern SoundBankSlot audio_bank_slots[];

/* Upload a sound slot's body to sound RAM and record its owner when the marker matches and the whole body transfers. */
s16 transfer_sound_slot_body_to_spu(s32 owner, s16 entry_id)
{
    s32 updated_value;
    s16 marker;
    SoundBankSlot *entries;
    SoundBankSlot *entry;

    entries = audio_bank_slots;
    entry = &entries[entry_id];
    marker = entry->marker;
    if (marker == entry_id) {
        updated_value = SpuSetTransferStartAddr(entry->transfer.spu_address);
        if (write_spu_transfer_data(owner, entry->transfer.body_size) == entry->transfer.body_size) {
            entry->transfer.body_address = owner;
            entry->transfer.spu_address = updated_value;
            return marker;
        }
        return -1;
    }
    return -1;
}
