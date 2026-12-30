#ifndef DUNGEON_MONSTER_UNICORN_UNICORN_RECOIL_AND_DEFEAT_H
#define DUNGEON_MONSTER_UNICORN_UNICORN_RECOIL_AND_DEFEAT_H
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "shared/entity.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

struct SpriteFrameState;
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"








#include "shared/object_flags.h"
#include "shared/actor_action.h"




#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/monster/unicorn.h"
extern u8 unicorn_defeat_direction_frames[];
void update_unicorn_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_unicorn_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
#endif
