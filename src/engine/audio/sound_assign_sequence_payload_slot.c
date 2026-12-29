#include "common.h"

#include "engine/audio.h"
#include "engine/audio/data.h"
#include "slus.h"

/* Keeps the samples just read for the sound bank whose event this is: 17, 18, 20 and 24 are banks 0 to 3. */
void sound_assign_bank_payload(s32 selector) {
    s32 bank_command;
    void *payload;

    payload = read_sound_payload_slot();
    bank_command = selector & 0xFFFF;
    switch (bank_command) {
    case AUDIO_LOAD_BANK_0:
        audio_bank_owner_payloads[AUDIO_BANK_SEQUENCE] = payload;
        return;
    case AUDIO_LOAD_BANK_1:
        audio_bank_owner_payloads[AUDIO_BANK_COMMON] = payload;
        return;
    case AUDIO_LOAD_BANK_2:
        audio_bank_owner_payloads[AUDIO_BANK_SCENE] = payload;
        return;
    case AUDIO_LOAD_BANK_3:
        audio_bank_owner_payloads[AUDIO_BANK_SPECIAL] = payload;
        return;
    }
}
