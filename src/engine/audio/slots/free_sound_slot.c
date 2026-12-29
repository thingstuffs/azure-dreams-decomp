#include "common.h"
#include "engine/audio/slots.h"
#include "engine/audio/bank_table.h"

/* Releases an occupied slot's data and marks the slot free. */
void free_sound_slot(s16 slot_index) {
    SoundBankSlot *slots = audio_bank_slots;
    SoundBankSlot *slot = &slots[slot_index];
    s16 free_marker = SOUND_BANK_FREE;

    if (free_marker != slot->slot_id) {
        release_sound_ram_block(slot->transfer.spu_address);
        slot->slot_id = free_marker;
    }
}
