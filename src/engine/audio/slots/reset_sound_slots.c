#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/audio/slots.h"
#include "engine/audio/ram_block.h"
#include "engine/audio/bank_table.h"

#include "slus/data.h"

enum { SEQUENCE_SLOT_COUNT = 16 };

/* Resets the sound bank, sequence slot and sound RAM tables, and sets audio_timer_service_state[0] to 0x1000. */
void reset_sound_slots(void)
{
    s32 i;

    for (i = 0; i < SOUND_BANK_COUNT; i++) {
        audio_bank_slots[i].slot_id = -1;
        audio_bank_slots[i].transfer.preset19 = 0x7F;
        audio_bank_slots[i].transfer.preset1A = 0x7F;
        audio_bank_slots[i].transfer.pan = 0x40;
    }

    for (i = 0; i < SEQUENCE_SLOT_COUNT; i++) {
        audio_sequence_slots[i].bank_slot = -1;
        audio_sequence_slots[i].state = SEQUENCE_SLOT_FREE;
        audio_sequence_slots[i].right_gain = 0x7F;
        audio_sequence_slots[i].left_gain = 0x7F;
        audio_ram_blocks[i].size = 0;
        audio_ram_blocks[i].address = 0;
    }

    audio_timer_service_state[0] = 0x1000;
}
