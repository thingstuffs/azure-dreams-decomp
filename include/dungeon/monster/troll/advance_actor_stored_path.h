#ifndef DUNGEON_OVL_7F469800_P03_H
#define DUNGEON_OVL_7F469800_P03_H
#include "common.h"
#include "dungeon/level/direction_offsets.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "records/Rec_func_80172CC0_arg0.h"







#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dir_step.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "dungeon/level/room_flags.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status.h"
#include "shared/object_node.h"

#ifndef NULL
#define NULL 0
#endif
























extern void cycle_map_cell_flags(s16 x, s16 y, u16 flags);
extern void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 flags);
extern s32 check_movement_clearance_and_height(u32, void *, void *, s16);
extern s32 check_diagonal_side_height(s32 direction, s16 tile_x, s16 tile_y, s16 height);
extern s16 get_actor_height_difference(ActorRecord *left_record, ActorRecord *right_record);
extern s32 update_actor_proximity_flag(struct SpriteFrameState *source, ActorRecord *state, s32 lower_limit, s32 upper_limit, s8 *result);
extern s32 generate_random_value(void);
extern void update_actor_status_and_mp(ActorRecord *entity);
extern s16 sample_terrain_surface_height();
extern ActorRecord *prepare_directional_attack(ActorRecord *actor, SpriteFrameState *sprite, u32 facing, s32 distance, ActorRecord *target);
extern s16 get_tile_chebyshev_distance(void *, void *);
extern u32 check_entity_interaction_compatibility(ActorRecord *, ActorRecord *);
extern u8 troll_stored_path_frames[];
extern u8 troll_frame_set[];
extern u8 troll_frame_set_4[];
extern u8 D_80175E9C[];
extern u8 D_80175EA4[];
extern u8 troll_ranged_form_reset_direction_frames[];
void advance_troll_stored_path(ActorRecord *movement, ObjectPosition *actor_index, SpriteFrameState *actor, ActorRecord *path_state);
void reset_troll_facing_animation(ActorRecord *state, ObjectPosition *unused, SpriteFrameState *display, ActorRecord *entity);
#endif
