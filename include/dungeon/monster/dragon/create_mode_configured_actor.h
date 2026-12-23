#ifndef DUNGEON_OVL_9EF054_H
#define DUNGEON_OVL_9EF054_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_projectile_views.h"
#include "shared/position_views.h"
#include "dungeon/actor.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/animation.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
struct ObjectNodeHeader;



extern s32 generate_random_value(void);
struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
void dragon_slot_f_action_callback(ActorRecord *body, ObjectPosition *position,
                                   struct SpriteFrameState *sprite, ActorRecord *actor);
extern u8 dragon_slot_f_direction_frames[];
extern u8 dragon_slot_f_sleep_direction_frames[];

#include "dungeon/monster/dragon.h"
#endif
