#include "common.h"
#include "town/scene.h"
#include "engine/scene/command_words.h"
#include "town/scene/cd_header_offsets.h"


/* Find a record by its masked key and initialize it with the source data offset if empty. */
PackedResourceEntry *find_masked_record_and_initialize(PackedResourceEntry *entries, SceneObjectSet *set) {
    s32 record_key;
    PackedResourceEntry *record;

    record_key = set->flags & OBJECT_SET_KEY_MASK;
    record = find_entry_by_paired_key(entries, record_key);
    if (record->descriptor == NULL) {
        set->cd_header->byte_count = set->data - masked_record_cd_header_offset_base + 4;
        record->descriptor = set->cd_header;
        record->packed_key = record_key;
        record[1].descriptor = 0;
    }
    return record;
}
