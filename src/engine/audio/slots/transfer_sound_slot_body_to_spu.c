#include "common.h"

#include "engine/audio/slots.h"
#include "engine/audio/spu.h"
#include "engine/audio/bank_table.h"


/* Uploads a sound slot's whole body to sound RAM and records its addresses. Returns the slot id, or -1 on failure. */
s16 transfer_sound_slot_body_to_spu(void *body, s16 entry_id)
{
    s32 start_address;
    s16 marker;
    SoundBankSlot *entries;
    SoundBankSlot *entry;

    entries = audio_bank_slots;
    entry = &entries[entry_id];
    marker = entry->slot_id;
    if (marker == entry_id) {
        start_address = SpuSetTransferStartAddr(entry->transfer.spu_address);
        if (SpuWrite(body, entry->transfer.body_size) == entry->transfer.body_size) {
            entry->transfer.body_address = body;
            entry->transfer.spu_address = start_address;
            return marker;
        }
        return -1;
    }
    return -1;
}
