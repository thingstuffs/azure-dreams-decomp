#ifndef TOWN_SHOP_STAT_DISPLAY_H
#define TOWN_SHOP_STAT_DISPLAY_H
struct ActorRecord;
/* Format compared object statistics and populate display rows. */

#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_menu.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "shared/widget_views.h"
#include "engine/item.h"

typedef struct {
    s32 word;
    s8 tail;
} __attribute__((packed)) Text5;

typedef struct {
    s8 x;
    s8 y;
    s8 z;
} Vec3s;

extern PlayerRecord *primary_actor_record;
extern Text5 stat_gauge_text_prefix;
extern u8 stat_gauge_half_unit_marker[];
extern u8 stat_gauge_text_suffix[];
/* extern */
extern char stat_text_newline[];
extern Vec3s compared_stats_text_prefix;
extern char stat_text_format_separator[];
extern char compared_attack_value_prefix[];
extern char attack_defense_value_separator[];
extern s32 level_line_indent[2];
extern u8 level_line_break_text[];
extern u8 hp_label_text[];
extern u8 stat_pair_separator[];
extern u8 attack_defense_labels[];
#include "sdk/bzero.h"
#include "town/shop/position.h"

/* Unified declarations, checked against definitions and every merged caller. */
extern char *strcat(char *dst, const char *src);
extern char *func_8004E5A0(s32 value, u16 width, char *dst);
extern char *func_8004E634(u32 value, char *dst);
void set_storage_entry_text(ItemMenuPart *entry, char *text, s32 style, s16 x, s32 y);
extern u8 D_80089304[];

/* Functions defined in this translation unit. */
void *format_gauge_text(void *output, void *object);
s32 compare_values_to_display_code(s32 left, s32 right);
void *format_compared_stat_pairs(void *text, ActorRecord *stats);
void format_and_display_entity_stats(struct ActorRecord *stats, ItemMenuPart **panels);
void collect_selected_record_values(s32 *output, ActorRecord *record);
u8 *format_optional_signed_value(DungeonItemEntry *input, u8 *text);
void populate_display_rows(struct ActorRecord *actor, ItemMenuPart **display);

#endif
