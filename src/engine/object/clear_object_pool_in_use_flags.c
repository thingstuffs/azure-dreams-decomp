#include "common.h"

#include "engine/object.h"
#include "slus/data.h"

/* Marks all twenty window models of the runtime pool as not in use. */
void clear_object_pool_in_use_flags(void) {
    WindowModel *record;
    s32 record_index;

    record = runtime_object_pool;
    for (record_index = 0; record_index < 0x14; record_index++) {
        clear_word(&record->in_use);
        record++;
    }
}
