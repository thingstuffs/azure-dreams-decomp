#include "common.h"
#include "engine/item.h"
#include "dungeon/menu/state.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity.h"
#include "sdk/libc.h"
#include "shared/item_ids.h"

/* Sets item data from the supplied pointer or a lookup, copying fallback text when needed. */
void set_item_data_from_lookup(ItemViewBody *view, DungeonItemEntry *descriptor, char *item_text) {
    char *name_text;

    if (item_text != NULL) {
        view->item_text = item_text;
        return;
    }

    if (descriptor->kind == ITEM_KIND_FAMILIAR) {
        name_text = get_familiar_item_actor(descriptor)->creature.name;
    } else {
        ItemDataSlotRecord *slot = get_item_data_record(descriptor->kind, descriptor->subtype);

        name_text = slot != NULL ? slot->unidentified_name : NULL;
        if (slot == NULL) {
            ItemRecord *records = itemCategoryTable[descriptor->kind].records.full;
            view->original_text = records[descriptor->subtype].unidentified_name;
            slot = get_or_create_item_data(descriptor->kind, descriptor->subtype);
            name_text = slot != NULL ? slot->unidentified_name : NULL;
            view->item_text = name_text;
            strncpy(name_text, view->original_text, 12);
            return;
        }
    }

    view->item_text = name_text;
}
