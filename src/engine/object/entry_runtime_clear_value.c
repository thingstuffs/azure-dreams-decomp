#include "common.h"
#include "m2c_compat.h"

#include "engine/object.h"
#include "slus/data.h"

/* Clears each of the twenty 0x64-byte records in runtime_object_pool. */
void clear_object_pool_records(void) {
    Rec_D_80081FDC *record;
    s32 record_index;

    record = (Rec_D_80081FDC *)runtime_object_pool;
    record_index = 0;
    do {
        clear_word(&record->unk_00);
        record_index += 1;
        record++;
    } while (record_index < 0x14);
}
