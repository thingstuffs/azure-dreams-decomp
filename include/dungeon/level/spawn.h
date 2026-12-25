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
extern u16 spawn_category_weight_totals[];
#include "modules/town_ovl_3fe0d0_p00.h"
#include "engine/entity/experience_data.h"
#include "dungeon/level/floor_object_positions.h"
#include "dungeon/level/floor_object_sprite_sources.h"
#include "dungeon/system.h"
extern void func_80042640(void *, s32);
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
