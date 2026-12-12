#include "shared/entity.h"
#include "shared/record_ptrs.h"
#ifndef DUNGEON_OVL_7F0F7800_P05_H
#define DUNGEON_OVL_7F0F7800_P05_H
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"


struct SpriteFrameState;
extern void spend_actor_mp(ActorRecord *, s32);
extern u8 tyrant_attack_direction_frames[];
extern u8 tyrant_attack_hold_frames[];
void advance_tyrant_attack_animation(ActorRecord *action, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *actor);
void update_dungeon_actor_behavior(ActorRecord *actor_arg, ObjectPosition *context_arg, SpriteFrameState *map_object_arg, ActorRecord *actor_state_arg);
#endif
