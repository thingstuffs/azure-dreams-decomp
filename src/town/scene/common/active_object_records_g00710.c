#include "shared/dungeon_item_entries.h"
#include "town/shop/grid_menu.h"
#include "shared/object_node.h"
/* Item lists for the shop menu, opened through open_shop, and the read of what was selected. */
#include "town/scene/active_object_records_g00710.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town/scene/event.h"
#include "town/shop.h"
#include "engine/item.h"
#include "shared/item_ids.h"

/* Returns 1 if the item's record flags are 8 or 9 and get_goods_history_variant returns 0, else 0. */
s32 is_locked_flags_8_or_9_item(DungeonItemEntry *item) {
    s32 item_flags;
    ItemRecord *records;

    records = town_scene_root->links->item_categories[item->kind].records.full;
    item_flags = (s16)records[item->subtype].flags;
    if (get_goods_history_variant() == 0) {
        if (item_flags >= 8 && item_flags <= 9) {
            return 1;
        }
    }
    return 0;
}

/* Builds the furniture shop list: a first entry, the music box if F_sbs22_pad36 is set, furniture, gifts and remove
 * all furniture. */
DungeonItemEntry *build_furniture_and_gift_shop_list(DungeonItemEntry *unused)
{
    s32 record_count;
    s32 record_id;
    s32 count_through_furniture;
    s32 count_through_gifts;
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

    for (record_id = 1; record_id < ITEM_REMOVE_ALL_FURNITURE; record_id++) {
        count_through_furniture = record_count + record_id;
        slot = count_through_furniture - 1;
        checked_record = &town_event_records[slot];
        checked_record->kind = ITEM_KIND_FURNITURE;
        checked_record->subtype = record_id;
        if (is_locked_flags_8_or_9_item(checked_record) != 0) {
            checked_record->flags |= SHOP_ENTRY_UNAVAILABLE;
        }
    }

    record_count = count_through_furniture;
    for (record_id = 1; record_id < 6; record_id++) {
        count_through_gifts = record_count + record_id;
        town_event_records[count_through_gifts - 1].subtype = record_id;
        town_event_records[count_through_gifts - 1].kind = ITEM_KIND_GIFT;
    }

    record_count = count_through_gifts;
    last_record = count_through_gifts + town_event_records;
    record_count++;
    tail_base = town_event_records;
    end_record = last_record;
    end_record->kind = ITEM_KIND_FURNITURE;
    end_record->subtype = ITEM_REMOVE_ALL_FURNITURE;
    end_record = record_count + tail_base;
    end_record->kind = ITEM_KIND_NONE;
    end_record->subtype = 0;
    return tail_base;
}

/* Opens the shop with the entries of build_furniture_and_gift_shop_list, furniture and gifts; keeps and returns its
 * handle. */
ObjectNodeHeader *open_furniture_and_gift_shop(void) {
    clear_bytes(town_event_records, TOWN_EVENT_BUFFER_BYTES);
    build_furniture_and_gift_shop_list(town_event_records);
    return fur_shop_menu_node = town_scene_root->services->open_shop(0, SHOP_PRICE_BUY, 1, town_event_records);
}

/* Open the shop in mode 1 with a copy of the inventory, marking zero-price items unavailable. Save and return the
 * menu node. */
ObjectNodeHeader *open_shop_with_inventory_items(void) {
    clear_bytes(town_event_records, TOWN_EVENT_BUFFER_BYTES);
    copy_item_list_and_mark_unavailable(town_event_records);
    return fur_shop_menu_node = town_scene_root->services->open_shop(0, SHOP_PRICE_SELL, 1, town_event_records);
}

/* Keep the shop menu's selected index in fur_shop_cached_selected_index and return the menu's result. */
s32 cache_shop_selection_and_return_result(void) {
    GridMenuObject *shop = NODE_BODY(fur_shop_menu_node);
    fur_shop_cached_selected_index = shop->selected_index;
    return shop->result;
}
