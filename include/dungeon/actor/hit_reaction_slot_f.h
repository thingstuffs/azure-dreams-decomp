#ifndef INCLUDE_DUNGEON_ACTOR_HIT_REACTION_SLOT_F_H
#define INCLUDE_DUNGEON_ACTOR_HIT_REACTION_SLOT_F_H

/* Contracts owned by src/dungeon/func_80F908F4.c. */
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

void begin_actor_hit_reaction(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 zu_slot_f_roar_direction_frames[];
#endif
