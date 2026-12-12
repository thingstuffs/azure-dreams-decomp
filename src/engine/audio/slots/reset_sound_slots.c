#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/audio/slots.h"
#include "engine/audio/ram_block.h"
#include "engine/audio/bank_table.h"

extern s32 audio_slot_service_word[3]; /* forced hi/lo via size > 8 */

/* Resets the sound slot tables to their free defaults and restores the global counter. */
void reset_sound_slots(void)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        audio_bank_slots[i].marker = -1;
        audio_bank_slots[i].transfer.preset19 = 0x7F;
        audio_bank_slots[i].transfer.preset1A = 0x7F;
        audio_bank_slots[i].transfer.pan = 0x40;
    }

    for (i = 0; i < 16; i++) {
        audio_sequence_slots[i].sequence_id = -1;
        audio_sequence_slots[i].state = 0;
        audio_sequence_slots[i].right_gain = 0x7F;
        audio_sequence_slots[i].left_gain = 0x7F;
        audio_ram_blocks[i].size = 0;
        audio_ram_blocks[i].address = 0;
    }

    audio_slot_service_word[0] = 0x1000;
}
