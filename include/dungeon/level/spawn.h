#ifndef DUNGEON_FLOOR_SPAWNS_H
#define DUNGEON_FLOOR_SPAWNS_H
#include "common.h"
#include "dungeon/level/floor_label.h"
#include "dungeon/level/experience_data.h"
#include "dungeon/item/monster_resource_slots_g00325.h"
#include "modules/dungeon_floor_switch_owners.h"
#include "shared/dungeon_item_entries.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_floor.h"
#include "shared/object_node.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/system/random_range.h"
#include "engine/node.h"
#include "dungeon/system/random.h"
#include "dungeon/item.h"
struct ObjectNodeHeader;
typedef MonsterFactory SpawnFunc;
extern u16 spawn_cumulative_weights[];
#include "modules/town_ovl_3fe0d0_p00.h"
#include "engine/entity/experience_data.h"
#include "dungeon/level/floor_object_positions.h"
#include "dungeon/level/floor_object_sprite_sources.h"
#include "dungeon/system.h"
extern struct SpritePartCommand *floor_digit_sprite_sources[];
extern struct SpritePartCommand floor_label_sprite_source[2];
extern struct SpritePartCommand special_floor_label_sprite_source[4];
s32 is_floor_item_tile_occupied(s32 excluded_slot, s16 x, s16 y);
void populate_floor_item_records(void);
void build_cumulative_item_weights(void);
s32 select_weighted_floor_item(s8 *category_out, s8 *item_out);
void scatter_random_coins_on_floor(void);
void restore_spawns_and_place_floor_traps(void);
extern u8 floor_special_item_selected[];

/* Return value of select_floor_item_with_special_overrides. */
enum FloorPickResult {
    FLOOR_PICK_WEIGHTED = 0, /* The weighted selection can be empty or replaced by a pending fruit or egg */
    FLOOR_PICK_SPECIAL = 1, /* Keep the floor-specific item selected for the current quest or collar */
};

/* The rarity of a floor item, from its ITEM_RARITY_MASK flags. */
enum FloorItemRarity {
    ITEM_RARITY_COMMON = 0, /* Give an eligible floor item weight 128 in both the category total and the item draw */
    ITEM_RARITY_UNCOMMON = 1, /* Give an eligible floor item weight 85 in both stages of selection */
    ITEM_RARITY_RARE = 2, /* Give an eligible floor item weight 32 in both stages of selection */
    ITEM_RARITY_VERY_RARE = 3, /* Give an eligible floor item the minimum positive weight of one */
};

/* Values of item_weight in both stages of random floor item selection. */
enum FloorItemWeight {
    ITEM_WEIGHT_EXCLUDED = 0, /* Skip items excluded from random selection on this floor */
    ITEM_WEIGHT_VERY_RARE = 1, /* Give very rare items the smallest positive share */
    ITEM_WEIGHT_RARE = 0x20, /* Give rare items a smaller share than uncommon items */
    ITEM_WEIGHT_UNCOMMON = 0x55, /* Weight uncommon items below common items */
    ITEM_WEIGHT_COMMON = 0x80, /* Give common items the largest share */
};

/* Final index of spawn_cumulative_weights after the category scan. */
enum FloorWeightIndex {
    /* Stop the category scan here and draw against the grand total in this slot */
    FLOOR_ITEM_WEIGHT_TOTAL_INDEX = 19,
};

/* The third argument of create_floor_label_sprite. */
enum FloorLabelTint {
    /* Use neutral color for the regular tower label and digits, including the special top-floor label */
    FLOOR_LABEL_NORMAL = 0,
    FLOOR_LABEL_TINTED = 1, /* Tint the Second Tower floor label and its digits red */
};

#endif
