#ifndef TOWN_SCENE_ACTIVE_OBJECT_RECORDS_G00710_H
#define TOWN_SCENE_ACTIVE_OBJECT_RECORDS_G00710_H
/* Item lists for the shop menu, opened through open_shop, and the read of what was selected. */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "script_symbols.h"
#include "shared/dungeon_item_entries.h"
#include "shared/town_event_buffer.h"
#include "town/scene.h"


#include "modules/town_ovl_3ef1c8.h"
extern DungeonItemEntry fur_shop_event_list_seed_record;
extern DungeonItemEntry sell_list_header;
DungeonItemEntry *copy_item_list_and_mark_unavailable(DungeonItemEntry *buffer);
extern s32 fur_shop_cached_selected_index;
extern struct ObjectNodeHeader *fur_shop_menu_node;

s32 is_locked_flags_8_or_9_item(DungeonItemEntry *item);
DungeonItemEntry *build_furniture_and_gift_shop_list(DungeonItemEntry *unused);
struct ObjectNodeHeader *open_furniture_and_gift_shop(void);
struct ObjectNodeHeader *open_shop_with_inventory_items(void);
s32 cache_shop_selection_and_return_result(void);

#endif
