#include "common.h"
#include "town/scene/cd_header_offsets.h"
#include "town/scene.h"
#include "town/scene/object.h"


/* Gets an entry by its masked key and initializes its offset slot if empty. */
TownCdHeaderEntry *get_or_init_masked_entry(TownCdHeaderEntry *entries, TownObjectSet *descriptor) {
    s32 entry_key;
    s32 *slot_addr;
    TownCdHeaderEntry *result;
    TownCdHeaderEntry *entry;

    entry_key = descriptor->flags & 0x3FFF0000;
    entry = find_entry_by_paired_key(entries, entry_key);
    result = entry;
    if (entry->header_address == NULL) {
        *descriptor->cd_header = (descriptor->data - scene_cd_header_offset_base) + 4;
        slot_addr = descriptor->cd_header;
        entry->key = entry_key;
        entry[1].header_address = 0;
        entry->header_address = slot_addr;
    }
    return result;
}
