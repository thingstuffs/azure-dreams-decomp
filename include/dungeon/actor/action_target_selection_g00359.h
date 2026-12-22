#ifndef DUNGEON_ACTOR_ACTION_TARGET_SELECTION_G00359_H
#define DUNGEON_ACTOR_ACTION_TARGET_SELECTION_G00359_H
/* Action target selection shared declarations. */

#include "dungeon/level/terrain_surface_height_api.h"
#include "common.h"
#include "dungeon/level/direction_offsets.h"
#include "shared/dungeon_floor.h"
#include "shared/game_work.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/actor_status.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_links.h"

/* (arg3 + (((S_800CA444_1 *)arg3)->unk_71 & 0x7F)) in step_actor_along_route */

s16 get_offset_map_cell_value_and_flags(s16 x, s16 y, s16 offset_index, u16 *flags);
#include "dungeon/item/find_active_rect_containing_point_api.h"
s32 update_actor_proximity_flag(struct SpriteFrameState *sprite, ActorRecord *actor, s32 lower_limit, s32 upper_limit, s8 *result);
#include "dungeon/level/tile_flags.h"
extern ActorRecord *prepare_directional_attack(ActorRecord *actor, SpriteFrameState *sprite, u32 facing, s32 distance, ActorRecord *target);
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/player/object/action_state.h"


/* Functions defined in this file. */
s32 check_adjacent_step_clear(u32 action_flags, SpriteFrameState *sprite, ActorRecord *actor, u16 height_offset);
void step_actor_along_route(ActorRecord *body, s32 unused, SpriteFrameState *sprite, ActorRecord *actor);

#endif
