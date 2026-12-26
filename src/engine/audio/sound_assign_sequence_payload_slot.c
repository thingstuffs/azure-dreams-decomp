#include "common.h"

#include "engine/audio.h"
#include "engine/audio/data.h"
#include "slus.h"

/* Keeps the samples just read for the sound bank whose event this is: 17, 18, 20 and 24 are banks 0 to 3. */
void sound_assign_bank_payload(s32 selector) {
    s32 slot_id;
    void *payload;

    payload = read_sound_payload_slot();
    slot_id = selector & 0xFFFF;
    switch (slot_id) {                              /* irregular */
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
