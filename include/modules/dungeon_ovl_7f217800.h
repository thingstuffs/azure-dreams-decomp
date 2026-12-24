#ifndef DUNGEON_OVL_7F217800_H
#define DUNGEON_OVL_7F217800_H
#include "common.h"
#include "engine/node.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "dungeon/system/random.h"
#include "dungeon/actor/status.h"
struct ObjectNodeHeader;
struct ObjectNodeHeader;

extern void func_80158A8C(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite);
extern u8 stealth_slot_c_direction_frames[];
extern u8 stealth_slot_c_sleep_direction_frames[];

extern ObjectNodeHeader *allocate_list_node(s32 flags, ObjectNodeHeader **list_head);

void * func_80158854(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height);
#endif
