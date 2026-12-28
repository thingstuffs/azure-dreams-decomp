#include "common.h"
#include "engine/scene/command_words.h"
#include "town/scene/cd_header_offsets.h"
#include "town/scene.h"
#include "town/scene/object.h"


/* Finds the packed resource entry for the set's key; if it is new, fills in the key and the set's CD read header and
 * ends the list after it. */
PackedResourceEntry *get_or_init_masked_entry(PackedResourceEntry *entries, FlagPairObjectSet *descriptor) {
    s32 entry_key;
    CdReadDescriptor *cd_header;
    PackedResourceEntry *result;
    PackedResourceEntry *entry;

    entry_key = descriptor->flags & OBJECT_SET_KEY_MASK;
    entry = find_resource_by_packed_key(entries, entry_key);
    result = entry;
    if (entry->descriptor == NULL) {
        descriptor->cd_header->byte_count = (descriptor->data - scene_cd_header_offset_base) + 4;
        cd_header = descriptor->cd_header;
        entry->packed_key = entry_key;
        entry[1].descriptor = 0;
        entry->descriptor = cd_header;
    }
    return result;
}
