#ifndef DUNGEON_MONSTER_MANOEVA_MANOEVA_TRANSFORM_AND_RESTORE_H
#define DUNGEON_MONSTER_MANOEVA_MANOEVA_TRANSFORM_AND_RESTORE_H
#include "dungeon/player/object.h"
#include "engine/entity.h"

struct ObjectNodeHeader;
/* Manoeva's transformation: starting it, following the stand-in and taking the record back when the stand-in is
 * removed. */

#include "common.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"

#include "dungeon/item.h"

#include "dungeon/player/object/action_state.h"
#include "shared/sprite_frame_state.h"
extern u8 manoeva_transform_direction_frames[16];

#include "dungeon/monster/manoeva.h"
void begin_manoeva_reappearance(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                ActorRecord *actor);

#endif
