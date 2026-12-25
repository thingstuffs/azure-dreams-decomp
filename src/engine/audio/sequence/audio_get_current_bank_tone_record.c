#include "common.h"
#include "sdk/libsnd.h"
#include "engine/audio/sequence.h"
#include "engine/audio/bank_table.h"

#include "slus/data.h"

/* Returns the tone record of the current bank for the command's program and the given tone. */
VagAtr *audio_get_current_bank_tone_record(AudioChannelControl *command, s32 tone) {
    SoundBankData *bank = audio_bank_slots[audio_current_bank_slot].source;
    s32 tone_index = (command->program << 4) + (tone & 0xFFFF);
    return &bank->tones[tone_index];
}
