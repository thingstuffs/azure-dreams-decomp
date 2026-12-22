#include "common.h"
#include "engine/cd.h"
#include "engine/item.h"
#include "slus.h"
#include "dungeon/system.h"

#include "shared/dungeon_item_entries.h"

/* Builds an item entry of kind 0x13 from the entry byte; returns the item view it opens. */
void *create_item_view_for_entry(int target, void *record_addr, int entry_value)
{
    DungeonItemEntry item;

    load_bin_nametwin();
    item.subtype = entry_value;
    item.kind = 0x13;
    drain_cd_command_queue();
    return create_item_view(target, 0, 0, &item, record_addr);
}
