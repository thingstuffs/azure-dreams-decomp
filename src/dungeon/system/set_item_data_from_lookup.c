#include "common.h"
#include "engine/item.h"
#include "dungeon/menu/state.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity.h"
#include "sdk/libc.h"
#include "shared/item_ids.h"

/* Sets item data from the supplied pointer or a lookup, copying fallback text when needed. */
void set_item_data_from_lookup(ItemViewBody *result, DungeonItemEntry *descriptor, char *item_text)
{
    char *item_data;

    if (item_text != 0) {
        result->item_text = item_text;
        return;
    }

    if (descriptor->kind == ITEM_KIND_FAMILIAR) {
        item_data = get_familiar_item_actor(descriptor)->creature.name;
    } else {
        ItemDataSlotRecord *slot = get_item_data_record(descriptor->kind, descriptor->subtype);

        item_data = slot != 0 ? slot->bytes : 0;
        if (slot == 0) {
            ItemRecord *records = itemCategoryTable[descriptor->kind].records.full;
            result->original_text = records[descriptor->subtype].unidentified_name;
            item_data = get_or_create_item_data(descriptor->kind, descriptor->subtype);
            result->item_text = item_data;
            strncpy(item_data, result->original_text, 12);
            return;
        }
    }

    result->item_text = item_data;
}
