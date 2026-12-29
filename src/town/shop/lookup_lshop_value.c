#include "common.h"
#include "engine/item.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/dialogue.h"
#include "town/shop.h"

/* Put the description of the item record at group and entry, with the shared suffix, into the shared text buffer. */
void prepare_lshop_item_description(s32 group_index, s32 entry_index) {
    TownResourceContext *root;
    TownResourceLinks *links;
    ItemCategory *groups;
    ItemRecord *entries;

    root = town_scene_root;
    links = root->links;
    groups = links->item_categories;
    entries = groups[group_index].records.full;
    prepare_shared_text_buffer(entries[entry_index].description);
}
