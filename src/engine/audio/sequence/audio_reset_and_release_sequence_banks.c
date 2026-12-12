#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/audio/slots.h"
#include "engine/audio/bank_table.h"

extern int audio_slot_service_word[3]; /* forced hi/lo via size > 8 */

/* Runs frame updates, processes active slots among the first eight, and resets the slot table. */
void audio_reset_and_release_sequence_banks(void)
{
    s32 slot_index;
    SoundBankSlot *slot;

    audio_reset_all_voices();

    if (audio_slot_service_word[0] > 0) {
        if (audio_slot_service_word[0] < 4) {
            close_timer_2_update_event();
        }
    }
    slot_index = 0;

    slot = audio_bank_slots;
    for (; slot_index < 8; slot_index++, slot++) {
        if (slot->marker >= 0) {
            release_sound_ram_block(slot->transfer.spu_address);
        }
    }

    reset_sound_slots();
}
