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
struct ObjectNodeHeader;
typedef struct floor_spawns_isolated_8028BAA4_ItemCategoryRow {
    u8 pad_00[0xC];
    s32 item_table;
} floor_spawns_isolated_8028BAA4_ItemCategoryRow;
typedef MonsterFactory SpawnFunc;
#define floor_spawns_isolated_8028BF0C_PAGE_8008 ((u8 *)0x80080000)
extern s32 generate_random_value(void);
extern s32 find_first_empty_floor_item_slot(void);
extern u8 floor_species_pool[];
extern s32 floor_loaded_content_flags[];
extern s32 test_resident_bit(s16 value);
extern s32 func_80033BC0(s32);
extern u16 spawn_category_weight_totals[];
#include "modules/town_ovl_3fe0d0_p00.h"
#include "engine/entity/experience_data.h"
#include "dungeon/level/floor_object_positions.h"
extern u8 *dungeon_trap_definitions_pointer[];
#include "dungeon/level/floor_object_sprite_sources.h"
#include "dungeon/system.h"
extern void func_80042640(void *, s32);
extern void retain_spawn_resource(s32, s32); /* Unprototyped: this call retains its local argument widths */
extern u8 *find_or_retain_sprite_resource_slot(s32, s32);
extern s32 linked_sprite_renderer_address[3];
void D_800A5AF0(FloorLabelTransitionBody *, struct ObjectPosition *, struct SpriteFrameState *);
extern void func_8004E634(s16, u8 *);
extern void *floor_digit_sprite_sources[];
extern u8 floor_label_sprite_source[];
extern u8 special_floor_label_sprite_source[];
s32 is_floor_item_tile_occupied(s32 excluded_slot, s16 x, s16 y);
void populate_floor_item_records(void);
void build_cumulative_item_weights(void);
s32 select_weighted_floor_item(s8 *category_out, s8 *item_out);
void generate_random_dungeon_item_drops(void);
void restore_spawns_and_place_floor_traps(void);
extern u8 floor_special_item_selected[];
#endif
