#include "town/scene/motion/coordinate_entries.h"
/* Build and submit active object records. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_80470EB8, CL:town/func_80470F3C, PD:town/image_3ef000:8001B318. */
#include "town/scene/active_object_records_g00710.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town/scene/event.h"
#include "town/shop.h"
#include "engine/item.h"

/* Checks whether the selected entry is 8 or 9 and query_priority_event_state returns zero. */
s32 check_selected_entry_8(DungeonItemEntry *item) {
    s32 entry_value;
    ItemCategory *categories;
    ItemRecord *records;

    categories = town_scene_root->unk_24->gridRows;
    records = categories[item->kind].records;
    entry_value = (s16)records[item->subtype].flags;
    if (query_priority_event_state() == 0) {
        if ((u32)(entry_value - 8) < 2U) {
            return 1;
        }
    }
    return 0;
}

/* Builds a terminated record list with an optional entry and flags checked records. */
u8 *build_town_event_records(u8 *unused)
{
    s32 record_count;
    s32 record_id;
    s32 checked_count;
    s32 plain_count;
    s32 checked_tag;
    u32 plain_tag;
    u32 last_address;
    register DungeonItemEntry *records;
    DungeonItemEntry *optional_record;
    DungeonItemEntry *checked_base;
    DungeonItemEntry *checked_record;
    u8 *plain_base;
    DungeonItemEntry *plain_record;
    u8 *tail_base;
    u32 end_offset;
    DungeonItemEntry *end_record;

    records = (DungeonItemEntry *)town_event_records;
    *records = fur_shop_event_list_seed_record;
    record_count = 1;
    if (get_script_flag_mask(F_sbs22_pad36) != 0) {
        record_count = 2;
        optional_record = records + 1;
        optional_record->kind = 0xD;
        optional_record->subtype = 4;
        optional_record->flags = 0;
        optional_record->amount = 0;
    }

    record_id = 1;
    checked_base = records;
    checked_tag = 0x18;
    do {
        checked_count = record_count + record_id;
        checked_record = (DungeonItemEntry *)((u32)((checked_count - 1) * 4) + (unsigned long)checked_base);
        checked_record->kind = checked_tag;
        checked_record->subtype = record_id;
        if (check_selected_entry_8(checked_record) != 0) {
            checked_record->flags |= 0x80;
        }
        record_id++;
    } while (record_id < 0x20);

    record_count = checked_count;
    record_id = 1;
    plain_base = town_event_records;
    plain_tag = 0xB;
    do {
        plain_count = record_count + record_id;
        plain_record = (DungeonItemEntry *)((u32)((plain_count - 1) * 4) + (unsigned long)plain_base);
        plain_record->subtype = record_id;
        record_id++;
        plain_record->kind = plain_tag;
    } while (record_id < 6);

    record_count = plain_count;
    last_address = plain_count * 4;
    record_count++;
    tail_base = town_event_records;
    last_address += (u32)tail_base;
    end_record = (DungeonItemEntry *)last_address;
    end_record->kind = 0x18;
    end_record->subtype = 0x20;
    end_offset = record_count * 4;
    end_record = (DungeonItemEntry *)(end_offset + (unsigned long)tail_base);
    end_record->kind = 0;
    end_record->subtype = 0;
    return tail_base;
}

/* Register the checked event records through the shared open_shop service in mode 0. */
TownShopHandle *register_check_event_records(void) {
    clear_bytes(town_event_records, 0x100);
    build_town_event_records(town_event_records);
    return scene_registered_event_handle = (TownShopHandle *)town_scene_root->services->open_shop(0, 0, 1, town_event_records);
}

/* Register coordinate event records through the shared open_shop service in mode 1. */
TownShopHandle *register_coordinate_event_records(void) {
    clear_bytes(town_event_records, 0x100);
    copy_and_terminate_coordinate_entries(town_event_records);
    return scene_registered_event_handle = (TownShopHandle *)town_scene_root->services->open_shop(0, 1, 1, town_event_records);
}

/* Cache the value at offset 0x24 and return the value at offset 0x20. */
s32 cache_event_handle_value_and_get_id(void) {
    fur_shop_cached_event_handle_value = scene_registered_event_handle->unk_24;
    return scene_registered_event_handle->unk_20;
}
