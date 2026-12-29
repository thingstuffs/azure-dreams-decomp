#ifndef DUNGEON_MONSTER_DEATH_ACTOR_STATUS_FLAGS_G00165_H
#define DUNGEON_MONSTER_DEATH_ACTOR_STATUS_FLAGS_G00165_H
#include "dungeon/system/get_tile_chebyshev_distance_api.h"
#include "engine/entity/effect_slots.h"
/* Advances Death's action state and directional animation while processing status flags. */

#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/death.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"



#include "dungeon/player/object/action_state.h"
#include "dungeon/system/random.h"
void func_801743F0(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
#include "dungeon/monster/death_frames.h"
extern u8 death_wake_direction_frames[];

void update_sleeping_death(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

#endif
