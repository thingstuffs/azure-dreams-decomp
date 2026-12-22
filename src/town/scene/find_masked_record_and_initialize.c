#include "common.h"
#include "town/scene.h"

extern s8 D_8001DCCC[];

/* Find a record by its masked key and initialize it with the source data offset if empty. */
PackedResourceEntry *find_masked_record_and_initialize(PackedResourceEntry *entries, TownObjectSet *source) {
    s32 record_key;
    PackedResourceEntry *record;

    record_key = source->flags & 0x3FFF0000;
    record = find_entry_by_paired_key(entries, record_key);
    if (record->descriptor == NULL) {
        *source->cd_header = source->data - D_8001DCCC + 4;
        record->descriptor = source->cd_header;
        record->packed_key = record_key;
        record[1].descriptor = 0;
    }
    return record;
}
