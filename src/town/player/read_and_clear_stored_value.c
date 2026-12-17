#include "common.h"
#include "town/player.h"
#include "town/player/pending_record_values_g00577.h"

/* Read and clear the stored value, returning its lower 31 bits. */
s32 read_and_clear_stored_value(void) {
    s32 stored_value = pending_record_value[0];
    pending_record_value[0] = 0;
    return stored_value & 0x7FFFFFFF;
}
