#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/audio/slots.h"
#include "engine/audio/bank_table.h"

#include "slus/data.h"
#include "slus.h"

/* Return without performing any work. The call has the form of SsSetTableSize(char *, short, short) of the sound library:
 * a table and two counts, and its 0x210 bytes are three sequence entries of 0xB0 (SS_SEQ_TABSIZ). */
void noop_audio_init_hook(char *unused_table, s16 unused_1, s16 unused_2) {
}

/* Resets all voices, closes the timer event if it was in use, frees the sound RAM of used banks among the first
 * eight and resets the slot tables. */
void audio_reset_and_release_sequence_banks(void)
{
    s32 slot_index;

    audio_reset_all_voices();

    if (audio_timer_service_state[0] > 0) {
        if (audio_timer_service_state[0] < 4) {
            close_timer_2_update_event();
        }
    }
    slot_index = 0;

    for (; slot_index < 8; slot_index++) {
        if (audio_bank_slots[slot_index].slot_id >= 0) {
            release_sound_ram_block(audio_bank_slots[slot_index].transfer.spu_address);
        }
    }

    reset_sound_slots();
}
