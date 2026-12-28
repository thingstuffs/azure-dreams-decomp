#ifndef DUNGEON_MONSTER_CYCLONE_FACE_TARGET_AND_START_ACTION_G00250_H
#define DUNGEON_MONSTER_CYCLONE_FACE_TARGET_AND_START_ACTION_G00250_H
#include "dungeon/level/tile_flags.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"

struct ObjectPosition;
/* Face target and start action. Shared declarations. */
/* Faces the target or searches ahead before starting the actor's action. */

#include "common.h"
#include "dungeon/monster/cyclone.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/dir_step.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/player/object.h"




extern u8 cyclone_appetite_direction_frames[];

#include "engine/graphics/select_sprite_entry_api.h"

void face_target_and_begin_cyclone_appetite_change(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

#include "shared/object_node.h"

#endif
