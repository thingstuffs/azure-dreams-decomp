#ifndef DUNGEON_ACTOR_ACTION_TARGET_SELECTION_G00359_H
#define DUNGEON_ACTOR_ACTION_TARGET_SELECTION_G00359_H
/* Action target selection shared declarations. */

#include "common.h"
#include "dungeon/level/direction_offsets.h"
#include "shared/dungeon_floor.h"
#include "shared/game_work.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "m2c_compat.h"
#include "shared/actor_status.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_links.h"

typedef struct S_800CA444_4 {
    u8 pad_00[0x58];
    s32 unk_58;
} S_800CA444_4;

/* *D_800814A8 in step_actor_along_route */
/* (arg3 + (((S_800CA444_1 *)arg3)->unk_71 & 0x7F)) in step_actor_along_route */

/* object in check_adjacent_step_clear */
s16 get_offset_map_cell_value_and_flags(s16 x, s16 y, s16 offset_index, u16 *flags);
#include "dungeon/item/find_active_rect_containing_point_api.h"
s32 update_actor_proximity_flag(struct SpriteFrameState *source, ActorRecord *state, s32 lower_limit, s32 upper_limit, s8 *result);
void update_actor_status_and_mp(ActorRecord *entity);
/* object in try_attack_target_tile */
#include "dungeon/level/tile_flags.h"
extern struct Ent *prepare_directional_attack(void *, void *, s32, s32, void *);
extern s32 get_actor_height_difference(s32, void *);
extern s16 try_claim_dungeon_action_slot(void *);

extern s16 sample_terrain_surface_height(s32 x, s32 y, s16 min_height);

/* Functions defined in this translation unit. */
s32 check_adjacent_step_clear(u32 action_flags, SpriteFrameState *sprite, ActorRecord *object, u16 height_offset);
void step_actor_along_route(ActorRecord *body, s32 unused, SpriteFrameState *sprite, ActorRecord *actor);

#endif
