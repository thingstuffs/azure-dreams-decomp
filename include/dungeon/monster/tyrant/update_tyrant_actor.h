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









extern void func_80042984(void *entity);
#include "engine/graphics/sprite_animation.h"
struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
extern ActorActionHandler tyrant_callbacks[];
void update_tyrant_actor(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite);
void update_dungeon_actor_behavior(ActorRecord *actor_arg, ObjectPosition *context_arg, SpriteFrameState *map_object_arg, ActorRecord *actor_state_arg);

/* Linked copies of update_tyrant_actor. */
void func_80158AA4(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);
void D_8016AAA4(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* update_dungeon_actor_behavior at 0x80158F68. */
void update_a_dungeon_actor_s_behavior_facing_animation_state(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

void D_8014CAA4(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);

void D_8014CF68(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

void D_8015EAA4(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);

void D_8015EF68(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

void tyrant_action_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

#endif
