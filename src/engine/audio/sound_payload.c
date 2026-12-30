/* Shared sound payload pointer storage and accessors. */
#include "common.h"
#include "engine/audio/data.h"

static void *sound_payload_buffer = NULL;

/* Return the sound payload to send next. */
void *read_sound_payload_slot(void) {
    return sound_payload_buffer;
}

/* Set the sound payload to send next. */
void set_sound_payload_slot(void *payload) {
    sound_payload_buffer = payload;
}
