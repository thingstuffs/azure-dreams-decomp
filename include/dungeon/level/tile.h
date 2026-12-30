#ifndef DUNGEON_ENGINE_TILE_MAP_H
#define DUNGEON_ENGINE_TILE_MAP_H
#include "common.h"
#include "shared/dir_step.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_item_entries.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/record_ptrs.h"
#include "modules/dungeon_engine_tile_map_fragment_b48c8.h"
#include "modules/dungeon_engine_tile_map_abi_views.h"
#include "dungeon/level/check_diagonal_side_height.h"
#include "modules/dungeon_engine_tile_map_fragment_b5d50.h"
#include "dungeon/level.h"

ActorRecord *find_object_near_tile_height(s32 tile_x, s32 tile_y, s32 target_height);
void set_tile_flags_or_count_occupant(s16 x, s16 y, u16 update_mask);

#endif
