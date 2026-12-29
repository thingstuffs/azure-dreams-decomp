#ifndef DUNGEON_MONSTER_GOLEM_ACTOR_ACTION_DISPLAY_G00034_H
#define DUNGEON_MONSTER_GOLEM_ACTOR_ACTION_DISPLAY_G00034_H
/* Starts Golem's attack on the tile it faces, with or without checking for a target first. */

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/item/get_actor_height_difference_api.h"

typedef struct Ent Ent;

extern u8 golem_attack_direction_frames[];

struct SpriteFrameState;

#include "dungeon/monster/golem.h"

#endif
