#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#ifndef DUNGEON_MONSTER_TYRANT_UPDATE_TYRANT_ATTACK_H
#define DUNGEON_MONSTER_TYRANT_UPDATE_TYRANT_ATTACK_H
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/tyrant/update_tyrant_actor.h"


struct SpriteFrameState;
extern u8 tyrant_attack_direction_frames[];
extern u8 tyrant_attack_hold_frames[];
void update_tyrant_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
#endif
