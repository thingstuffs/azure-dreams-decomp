#ifndef TOWN_SHOP_STAT_DISPLAY_H
#define TOWN_SHOP_STAT_DISPLAY_H
#include "engine/util.h"
struct ActorRecord;
/* Compare current attack and defense with their base values and show equipped items with signed bonuses. */

#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_menu.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/widget_views.h"
#include "engine/item.h"
#include "sdk/libc.h"

extern char stat_gauge_text_prefix[5];
extern u8 stat_gauge_full_unit_marker[];
extern u8 stat_gauge_half_unit_marker[];
extern u8 stat_gauge_text_suffix[];

extern char compared_stats_text_prefix[3];
extern char stat_text_format_separator[];
extern char compared_attack_value_prefix[];
extern char attack_defense_value_separator[];
#include "town/data.h"
#include "sdk/bzero.h"
#include "town/shop/position.h"

extern char stat_value_default_prefix_text[];

s32 compare_values_to_display_code(s32 left, s32 right);
u8 *format_optional_signed_value(DungeonItemEntry *item, u8 *text);

/* compare_values_to_display_code selects a marker for a current stat relative to its base. */
enum StatComparison {
    STAT_UNCHANGED = 0, /* Omit the comparison marker when the two values match */
    STAT_DECREASED = 3, /* Mark a current value below its base */
    STAT_INCREASED = 4, /* Mark a current value above its base */
};

#endif
