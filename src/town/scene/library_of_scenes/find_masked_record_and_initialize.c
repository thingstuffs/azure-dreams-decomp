#include "common.h"
#include "town/scene.h"
#include "engine/scene/command_words.h"
#include "town/scene/cd_header_offsets.h"

/* Returns the object set's entry in the packed resource list, first appending it with its CD header and byte count if
 * it is absent. */
PackedResourceEntry *find_masked_record_and_initialize(PackedResourceEntry *entries, SceneObjectSet *set) {
    s32 record_key;
    PackedResourceEntry *record;

    record_key = set->flags & OBJECT_SET_KEY_MASK;
    record = find_resource_by_packed_key(entries, record_key);
    if (record->descriptor == NULL) {
        set->cd_header->byte_count = set->cd_load_end - masked_record_cd_header_offset_base + 4;
        record->descriptor = set->cd_header;
        record->packed_key = record_key;
        record[1].descriptor = NULL;
    }
    return record;
}
