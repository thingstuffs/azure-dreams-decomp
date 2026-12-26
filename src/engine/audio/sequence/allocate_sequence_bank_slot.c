#include "common.h"
#include "engine/audio/sequence.h"
#include "slus.h"

/* Sound driver "sequence slot" table; 8 entries, 12 bytes each. */


/* Registers a recognized sequence header in the first free slot, returning its index or -1 on failure. */
s16 allocate_sequence_bank_slot(SequenceData *header, s32 sequence_id)
{
    u32 magic = header->identifier;
    SoundSequenceSlot *slot;
    s32 slot_index;
    s32 free_id;

    if (magic != SEQUENCE_MAGIC_SEQ && magic != SEQUENCE_MAGIC_MIDI && magic != SEQUENCE_MAGIC_KDT) {
        return -1;
    }
    slot_index = 0;
    free_id = -1;
    slot = audio_sequence_slots;
    while (slot_index < 8) {
        if (slot->sequence_id == free_id) {
            slot->data = header;
            slot->sequence_id = sequence_id;
            slot->state = SEQUENCE_SLOT_LOADED;
            return slot_index;
        }
        slot_index++;
        slot++;
    }
    return -1;
}
