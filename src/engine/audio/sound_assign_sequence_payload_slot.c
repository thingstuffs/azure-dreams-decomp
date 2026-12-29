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
    case 17:
        audio_bank_owner_payloads[0] = payload;
        return;
    case 18:
        audio_bank_owner_payloads[1] = payload;
        return;
    case 20:
        audio_bank_owner_payloads[2] = payload;
        return;
    case 24:
        audio_bank_owner_payloads[3] = payload;
        return;
    }
}
