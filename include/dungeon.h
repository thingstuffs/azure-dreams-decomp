#ifndef DUNGEON_H
#define DUNGEON_H
struct ActorRecord;
/* Prototypes of the functions defined in src/dungeon/. */

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

struct ActionState;
struct ActorMotion;

/* item_tile_distance.c */
s16 get_byte_coordinate_chebyshev_distance(s32 start_x, s32 start_y, s32 end_x, s32 end_y);

/* salaman_turn_and_path_movement.c */
void dispatch_actor_behavior_state(ActorRecord *actor_state, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);

#include "dungeon/system/reserved_hook.h"

#include "dungeon/system/reserved_hook_alt.h"

#endif
