#ifndef TOWN_SCENE_ACTIVE_OBJECT_RECORDS_G00710_H
#define TOWN_SCENE_ACTIVE_OBJECT_RECORDS_G00710_H
/* Build and submit active object records. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_80470EB8, CL:town/func_80470F3C, PD:town/image_3ef000:8001B318. */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "script_symbols.h"
#include "shared/dungeon_item_entries.h"
#include "shared/town_event_buffer.h"
#include "town/scene.h"

#include "town/scene/shop_registration_data.h"

#include "modules/town_ovl_3ef1c8.h"
extern DungeonItemEntry fur_shop_event_list_seed_record;
extern s32 fur_shop_cached_event_handle_value;
extern TownShopHandle *scene_registered_event_handle;

/* Functions defined in this translation unit. */
s32 check_selected_entry_8(DungeonItemEntry *item);
DungeonItemEntry *build_town_event_records(DungeonItemEntry *unused);
TownShopHandle *register_check_event_records(void);
TownShopHandle *register_coordinate_event_records(void);
s32 cache_event_handle_value_and_get_id(void);

#endif
