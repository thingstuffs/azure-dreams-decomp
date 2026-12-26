#ifndef DUNGEON_OVL_BBD094_H
#define DUNGEON_OVL_BBD094_H
#include "common.h"
#include "engine/node.h"
#include "shared/slus_callbacks.h"
#include "shared/object_node.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "dungeon/system/random.h"
#include "dungeon/actor/status.h"
struct ObjectNodeHeader;


extern ObjectNodeHeader *allocate_list_node(s32 flags, ObjectNodeHeader **list_head);

void func_8016AE9C(ActorRecord *body, ObjectPosition *position,
                   struct SpriteFrameState *sprite, ActorRecord *actor);
extern u8 nyuel_slot_f_direction_frames[];
extern u8 nyuel_slot_f_sleep_direction_frames[];
extern void func_8016AA98(void);


#endif
