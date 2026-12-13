#include "common.h"
#include "m2c_compat.h"
#include "town/scene.h"

extern s8 D_8001DCCC[];

/* Find a record by its masked key and initialize it with the source data offset if empty. */
TownCdHeaderEntry *find_masked_record_and_initialize(TownCdHeaderEntry *entries, TownObjectSet *source) {
    s32 record_key;
    TownCdHeaderEntry *record;

    record_key = source->flags & 0x3FFF0000;
    record = find_entry_by_paired_key(entries, record_key);
    if (record->header_address == NULL) {
        *source->cd_header = source->data - D_8001DCCC + 4;
        record->header_address = source->cd_header;
        record->key = record_key;
        record[1].header_address = 0;
    }
    return record;
}
