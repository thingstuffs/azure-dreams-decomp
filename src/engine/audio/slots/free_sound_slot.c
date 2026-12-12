#include "common.h"
#include "engine/audio/slots.h"
#include "engine/audio/sample_slot.h"

/* Releases an occupied slot's data and marks the slot free. */
void free_sound_slot(s16 slot_index) {
    SoundSampleSlot *slots = audio_bank_slots;
    SoundSampleSlot *slot = &slots[slot_index];
    s16 free_marker = -1;

    if (free_marker != slot->marker) {
        release_sound_ram_block(slot->transfer.spu_address);
        slot->marker = free_marker;
    }
}
