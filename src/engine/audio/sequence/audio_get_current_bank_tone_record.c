#include "common.h"
#include "sdk/libsnd.h"
#include "engine/audio/sequence.h"
#include "engine/audio/bank_table.h"

extern s16 audio_current_bank_slot[8]; /* forced hi/lo access via size > 8 (see gp-vs-hilo-extern-size) */

/* Returns the tone record of the current bank for the command's program (its first word) and the given tone. */
VagAtr *audio_get_current_bank_tone_record(void *row_data, s32 column) {
    s32 *row = row_data;
    SoundBankData *bank = audio_bank_slots[audio_current_bank_slot[0]].source;
    s32 tone_index = (*row << 4) + (column & 0xFFFF);
    return &bank->tones[tone_index];
}
