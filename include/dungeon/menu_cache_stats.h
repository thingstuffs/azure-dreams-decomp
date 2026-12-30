#ifndef DUNGEON_MENU_CACHE_STATS_H
#define DUNGEON_MENU_CACHE_STATS_H

#include "shared/entity.h"
#include "shared/item_menu.h"
#include "shared/sprite_part_command.h"

extern const char health_label[12];
extern const char tamer_label[12];
/* BYTES: five bytes of each of the three prefixes declared with word alignment are copied; with the alignment known the
 * copy uses aligned word loads, and without it build_actor_status_line grows by eight bytes of unaligned loads. */
extern const char cached_status_prefix[8] __attribute__((aligned(4)));
extern const char cached_status_break[];
extern const char *cached_status_label[2];
extern const char cached_status_separator[];
extern const char cached_gauge_prefix[8] __attribute__((aligned(4)));
extern const char cached_full_gauge_marker[4];
extern const char cached_half_gauge_marker[4];
extern const char cached_gauge_suffix[4];
extern const char cached_equipment_prefix[8];
extern const char cached_equipment_separator[4];
extern const char cached_comparison_prefix[4];
extern const char cached_comparison_marker_separator[4];
extern const char cached_comparison_attack_separator[4];
extern const char cached_comparison_defense_separator[8];
extern const char cached_comparison_base_separator[4];
extern const char cached_stat_prefix[8] __attribute__((aligned(4)));
extern const char cached_stat_suffix[8];
extern const char cached_stat_line_break[4];
extern const char cached_stat_separator[8];
extern char cached_stat_column_labels[24];
extern const char cached_hp_mp_break[4];
extern SpritePartCommand cached_opening_status_templates[4];

ItemMenuPart **layout_cached_display_pair(ActorRecord *actor, ItemMenuPart **entries, SpritePartCommand *content);
void build_actor_status_line(ActorRecord *actor, ItemMenuPart **parts);
char *format_cached_gauge_text(char *output, ActorRecord *actor);
char *format_cached_equipment_bonuses(char *output, ActorRecord *actor);
char *format_cached_attack_defense(char *output, ActorRecord *actor);
void draw_cached_actor_stats(ActorRecord *actor, ItemMenuPart **panels);

struct ShopFirstCallbackObject;

void forward_display_entry_update(ActorRecord *actor, ItemMenuPart **value);
ItemMenuPart *link_cached_monster_display_entries(ItemMenuPart **entries);
void initialize_actor_status_display(ActorRecord *actor, ItemMenuPart **entries, SpritePartCommand *content);

void layout_status_icons(ActorRecord *actor, ItemMenuPart **entries, SpritePartCommand *content);
void draw_party_actor_stats(ActorRecord *actor, ItemMenuPart **panels);
void initialize_party_display(ActorRecord *actor, ItemMenuPart **entries, SpritePartCommand *content);
ItemMenuPart *join_status_display_entries(ItemMenuPart **entries, struct ShopFirstCallbackObject *status);
void build_status_display(struct ShopFirstCallbackObject *status);
void reset_status_parts(struct ShopFirstCallbackObject *status);
void advance_status_opening(struct ShopFirstCallbackObject *status);
void layout_cached_opening_icons(ItemMenuPart **parts, s32 opening_step);
void release_status_entries(ItemMenuPart **entries);
void initialize_status_state(struct ShopFirstCallbackObject *status, ActorRecord *actor, s32 slot_index);
void change_status_display_target(ObjectNodeHeader *entry, ActorRecord *actor, s16 slot_index);

/* Size and draw order terminator of the dungeon status part list. */
enum CachedStatusPartCount {
    /* Allocate and release all dungeon status parts and end each draw order at this index */
    CACHED_STATUS_PART_COUNT = 25,
};

/* Opening parts in the dungeon status display built by reset_status_parts. */
enum DungeonStatusPart {
    DUNGEON_STATUS_ICON_BASE = 21, /* Begin the pair of animated opening icons */
    DUNGEON_STATUS_SECOND_ICON = 22, /* Draw the other opening icon alongside the first */
    DUNGEON_STATUS_ICON_END = 23, /* Stop clearing the opening icons before this index */
    DUNGEON_STATUS_PANEL = 24, /* Attach the panel whose height follows the combined icon spacing */
};

#endif
