#ifndef TOWN_EVENT_ENTRY_KIND_FILTERS_G00589_H
#define TOWN_EVENT_ENTRY_KIND_FILTERS_G00589_H
/* inferred-strong entry_kind_filters_g00589; shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800AC118, CL:town/func_800AC278, CL:town/func_800AC2D8, CL:town/func_800AC37C. */

#include "common.h"
struct DungeonItemEntry;
#include "script_symbols.h"
#include "engine/object/test_resident_bitmap_bit_api.h"

#define FIELD_U8(p, off) (*(u8 *)((u8 *)(p) + (off)))

extern s32 get_item_sell_money(struct DungeonItemEntry *entry);
extern s8 town_query_item_types[];
extern s32 town_query_sell_price_limits[];
#include "town/event.h"
extern u8 D_8006BC7A;
extern s32 *D_800D1038[];

/* Functions defined in this translation unit. */
s32 classify_listed_entry_type(struct DungeonItemEntry *entry);

#endif
