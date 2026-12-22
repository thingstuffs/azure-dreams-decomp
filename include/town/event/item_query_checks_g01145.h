#ifndef TOWN_EVENT_ITEM_QUERY_CHECKS_G01145_H
#define TOWN_EVENT_ITEM_QUERY_CHECKS_G01145_H
/* item query checks g01145. Shared declarations. */

#include "common.h"
#include "shared/object_node.h"
#include "slus/town_map_selection_data.h"
#include "town/player/carry_item.h"
#include "engine/object/test_resident_bitmap_bit_api.h"
#include "script_symbols.h"


struct DungeonItemEntry;

extern s16 town_query_group_ids[];
extern s16 item_query_group_resident_flags[];
#include "slus.h"
extern s8 town_query_item_types[];
extern s32 town_query_sell_price_limits[];
extern u8 takoyaki_item_response;
extern u8 **item_query_group_response_tables[];
extern struct {
    ObjectNodeHeader *head;
    int pad[2];
} active_node_list_head;
#include "town/map.h"
extern u8 carried_object_response_script[];
extern u8 person_slot_5_special_item_response_text[];
extern u8 person_slot_5_default_item_response_text[];
extern u8 person_slot_4_response_script[];

/* Functions defined in this file. */
#include "town/event.h"

#endif
