#include "common.h"
#include "engine/cd.h"
#include "engine/item.h"
#include "slus.h"
#include "dungeon/system.h"

#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"

/* Opens an item view for a familiar item with the given subtype and text, and returns the view. */
struct ObjectNodeHeader *create_item_view_for_entry(struct ObjectNodeHeader *owner, char *item_text, int subtype) {
    DungeonItemEntry item;

    load_bin_nametwin();
    item.subtype = subtype;
    item.kind = ITEM_KIND_FAMILIAR;
    drain_cd_command_queue();
    return create_item_view(owner, 0, ITEM_VIEW_DEFAULT, &item, item_text);
}

/* Opens the item view of entry zero with the given text; returns the view. */
struct ObjectNodeHeader *create_item_view_without_event(struct ObjectNodeHeader *owner, char *item_text) {
    return create_item_view_for_entry(owner, item_text, 0);
}
