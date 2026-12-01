#include "shared/entity.h"
#ifndef DUNGEON_OVL_7F0F7800_P01_H
#define DUNGEON_OVL_7F0F7800_P01_H
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "engine/texture.h"
#include "dungeon/level.h"


typedef void (*T_80170AA4_EntityCallback)(void *, void *, void *, void *);





   /* arg1 in func_80170AA4 */

extern void func_80042984(void *entity);
extern void advance_sprite_animation_and_textures(void *entity);
struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
extern T_80170AA4_EntityCallback tyrant_callbacks[];
void update_tyrant_actor(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite);
void update_dungeon_actor_behavior(ActorRecord *actor_arg, ObjectPosition *context_arg, SpriteFrameState *map_object_arg, ActorRecord *actor_state_arg);
#endif
