#ifndef TOWN_SHOP_STAT_DISPLAY_H
#define TOWN_SHOP_STAT_DISPLAY_H
struct ActorRecord;
/* Format compared object statistics and populate display rows. */

#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_menu.h"
#include "shared/entity.h"
#include "shared/widget_views.h"
#include "engine/item.h"

typedef struct {
    s32 word;
    s8 tail;
} __attribute__((packed)) Text5;

typedef struct {
    s8 text[3];
} Text3;

extern PlayerRecord *primary_actor_record;
extern Text5 stat_gauge_text_prefix;
extern u8 stat_gauge_full_unit_marker[];
extern u8 stat_gauge_half_unit_marker[];
extern u8 stat_gauge_text_suffix[];

extern Text3 compared_stats_text_prefix;
extern char stat_text_format_separator[];
extern char compared_attack_value_prefix[];
extern char attack_defense_value_separator[];
#include "town/data.h"
#include "sdk/bzero.h"
#include "town/shop/position.h"

/* Unified declarations, checked against definitions and every merged caller. */
extern char *strcat(char *dst, const char *src);
extern char *format_int_space_padded(s32 value, u16 width, char *dst);
extern char *uint_to_dec_str(u32 value, char *dst);
extern u8 stat_value_default_prefix_text[];

s32 compare_values_to_display_code(s32 left, s32 right);
u8 *format_optional_signed_value(DungeonItemEntry *item, u8 *text);

#endif
