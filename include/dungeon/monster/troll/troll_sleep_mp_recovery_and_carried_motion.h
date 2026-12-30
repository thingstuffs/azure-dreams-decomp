#ifndef DUNGEON_MONSTER_TROLL_TROLL_SLEEP_MP_RECOVERY_AND_CARRIED_MOTION_H
#define DUNGEON_MONSTER_TROLL_TROLL_SLEEP_MP_RECOVERY_AND_CARRIED_MOTION_H
#include "common.h"
#include "dungeon/monster/troll/path_frames.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/action_effects.h"

#include "shared/entity.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"















#include "dungeon/player/object/action_state.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/actor/motion.h"

#include "dungeon/monster/troll_frames.h"
#include "dungeon/system/random.h"


extern u8 troll_sword_wake_direction_frames[];
extern u8 troll_hammer_wake_direction_frames[];
extern u8 troll_bow_gun_wake_direction_frames[];



void update_sleeping_troll(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_in);
void wait_troll_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *actor);
void update_troll_parent_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *display, ActorRecord *actor);
#include "dungeon/monster/troll.h"
#endif
