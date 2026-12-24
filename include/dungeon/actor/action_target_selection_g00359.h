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

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/player/object/action_state.h"


/* Functions defined in this file. */
s16 check_adjacent_step_clear(u32 action_flags, SpriteFrameState *sprite, ActorRecord *actor, u16 height_offset);
void step_actor_along_route(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);

#endif
