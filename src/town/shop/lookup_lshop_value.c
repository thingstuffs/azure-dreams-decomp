#include "common.h"
#include "engine/item.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/dialogue.h"
#include "town/shop.h"

/* Look up a value by group and entry index and pass it to the handler. */
void lookup_lshop_value(s32 group_index, s32 entry_index) {
    Rec_D_80016000 *root;
    TownResourceLinks *level;
    ItemCategory *groups;
    ItemRecord *entries;

    root = town_scene_root;
    level = root->unk_24;
    groups = level->item_categories;
    entries = groups[group_index].records;
    prepare_shared_text_buffer(entries[entry_index].text_08);
}
