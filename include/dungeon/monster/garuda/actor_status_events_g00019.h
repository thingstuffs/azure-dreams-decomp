#ifndef DUNGEON_MONSTER_GARUDA_ACTOR_STATUS_EVENTS_G00019_H
#define DUNGEON_MONSTER_GARUDA_ACTOR_STATUS_EVENTS_G00019_H
#include "dungeon/monster/garuda_frames.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"
#include "engine/entity/effect_slots.h"
/* Updates Garuda's animation and its sleeping and MP-empty states; waking or regaining MP gives the action handler
 * back. */

#include "common.h"
#include "dungeon/monster/garuda.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/system/random.h"
void func_80173834(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 garuda_wake_direction_frames[];

struct SpriteFrameState;

void update_sleeping_garuda(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

#endif
