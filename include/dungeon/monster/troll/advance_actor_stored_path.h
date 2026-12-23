#ifndef DUNGEON_OVL_7F469800_P03_H
#define DUNGEON_OVL_7F469800_P03_H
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

























extern void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 flags);
extern s16 check_movement_clearance_and_height(s16, void *, void *, s16);
extern s16 get_actor_height_difference(ActorRecord *left_actor, ActorRecord *right_actor);
extern s32 generate_random_value(void);
extern s16 get_tile_chebyshev_distance(void *, void *);
extern s16 check_entity_interaction_compatibility(ActorRecord *, ActorRecord *);
extern u8 troll_form_13_reset_direction_frames[];
extern u8 troll_form_14_reset_direction_frames[];
extern u8 troll_ranged_form_reset_direction_frames[];
void reset_troll_facing_animation(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *display, ActorRecord *entity);
#endif
