#ifndef DUNGEON_MONSTER_GARUDA_ACTOR_STATUS_EVENTS_G00019_H
#define DUNGEON_MONSTER_GARUDA_ACTOR_STATUS_EVENTS_G00019_H
#include "dungeon/monster/garuda_frames.h"
/* Updates Garuda's animation and dispatches callbacks for active status effects. */

#include "common.h"
#include "dungeon/monster/garuda.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"

extern s32 get_entity_effect_value(ActorRecord *actor, s32 effect_id);
extern s16 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/player/object/action_state.h"
extern s32 generate_random_value(void);
extern void func_80173834(void *, void *, void *, void *);
extern u8 garuda_frame_set_1[];

struct SpriteFrameState;
void garuda_action_resume_address(ActorRecord *body, ObjectPosition *position,
                                  SpriteFrameState *sprite, ActorRecord *actor);

/* Functions defined in this file. */
void wait_garuda_status_and_animate(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

#endif
