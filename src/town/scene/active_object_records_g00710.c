#include "shared/dungeon_item_entries.h"
#include "town/scene/motion/coordinate_entries.h"
#include "town/shop/grid_menu.h"
#include "shared/object_node.h"
/* Build and submit active object records. */
#include "town/scene/active_object_records_g00710.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town/scene/event.h"
#include "town/shop.h"
#include "engine/item.h"
#include "shared/item_ids.h"

/* Checks whether the selected entry is 8 or 9 and query_priority_event_state returns zero. */
s32 check_selected_entry_8(DungeonItemEntry *item) {
    s32 entry_value;
    ItemRecord *records;

    records = town_scene_root->links->item_categories[item->kind].records.full;
    entry_value = (s16)records[item->subtype].flags;
    if (query_priority_event_state() == 0) {
        if (entry_value >= 8 && entry_value <= 9) {
            return 1;
        }
    }
    return 0;
}

/* Builds a terminated record list with an optional entry and flags checked records. */
DungeonItemEntry *build_town_event_records(DungeonItemEntry *unused)
{
    s32 record_count;
    s32 record_id;
    s32 checked_count;
    s32 plain_count;
    s32 slot;
    DungeonItemEntry *last_record;
    DungeonItemEntry *records;
    DungeonItemEntry *optional_record;
    DungeonItemEntry *checked_record;
    DungeonItemEntry *tail_base;
    DungeonItemEntry *end_record;

    records = town_event_records;
    *records = fur_shop_event_list_seed_record;
    record_count = 1;
    if (get_script_flag_mask(F_sbs22_pad36) != 0) {
        record_count = 2;
        optional_record = records + 1;
        optional_record->kind = ITEM_KIND_TOWN_ITEM;
        optional_record->subtype = ITEM_MUSIC_BOX;
        optional_record->flags = 0;
        optional_record->amount = 0;
    }

    for (record_id = 1; record_id < 0x20; record_id++) {
        checked_count = record_count + record_id;
        slot = checked_count - 1;
        checked_record = &town_event_records[slot];
        checked_record->kind = ITEM_KIND_FURNITURE;
        checked_record->subtype = record_id;
        if (check_selected_entry_8(checked_record) != 0) {
            checked_record->flags |= SHOP_ENTRY_UNAVAILABLE;
        }
    }

    record_count = checked_count;
    for (record_id = 1; record_id < 6; record_id++) {
        plain_count = record_count + record_id;
        town_event_records[plain_count - 1].subtype = record_id;
        town_event_records[plain_count - 1].kind = ITEM_KIND_GIFT;
    }

    record_count = plain_count;
    last_record = plain_count + town_event_records;
    record_count++;
    tail_base = town_event_records;
    end_record = last_record;
    end_record->kind = ITEM_KIND_FURNITURE;
    end_record->subtype = ITEM_REMOVE_ALL_FURNITURE;
    end_record = record_count + tail_base;
    end_record->kind = 0;
    end_record->subtype = 0;
    return tail_base;
}

/* Register the checked event records through the shared open_shop service in mode 0. */
ObjectNodeHeader *register_check_event_records(void) {
    clear_bytes(town_event_records, 0x100);
    build_town_event_records(town_event_records);
    return scene_registered_event_handle = town_scene_root->services->open_shop(0, 0, 1, town_event_records);
}

/* Register coordinate event records through the shared open_shop service in mode 1. */
ObjectNodeHeader *register_coordinate_event_records(void) {
    clear_bytes(town_event_records, 0x100);
    copy_and_terminate_coordinate_entries(town_event_records);
    return scene_registered_event_handle = town_scene_root->services->open_shop(0, 1, 1, town_event_records);
}

/* Cache the value at offset 0x24 and return the value at offset 0x20. */
s32 cache_event_handle_value_and_get_id(void) {
    GridMenuObject *shop = NODE_BODY(scene_registered_event_handle);
    fur_shop_cached_event_handle_value = shop->selected_index;
    return shop->result;
}
