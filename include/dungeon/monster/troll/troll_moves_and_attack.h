#ifndef DUNGEON_MONSTER_TROLL_TROLL_MOVES_AND_ATTACK_H
#define DUNGEON_MONSTER_TROLL_TROLL_MOVES_AND_ATTACK_H
#include "dungeon/level/terrain_surface_height_api.h"
#include "common.h"
#include "dungeon/monster/troll/path_frames.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/level/direction_offsets.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"







#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dir_step.h"
#include "dungeon/level/room_flags.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status.h"
#include "shared/object_node.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"
#include "dungeon/system/random.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/player/object.h"

























extern u8 troll_sword_hop_start_direction_frames[];
extern u8 troll_hammer_hop_start_direction_frames[];
extern u8 troll_bow_gun_hop_start_direction_frames[];
void begin_troll_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *display, ActorRecord *entity);

/* Tile budget for the initial bow gun scan and its continuation after misses. */
enum TrollBowGunRange {
    TROLL_BOW_GUN_RANGE = 10, /* Reach of the bow gun in tiles */
};

#endif
