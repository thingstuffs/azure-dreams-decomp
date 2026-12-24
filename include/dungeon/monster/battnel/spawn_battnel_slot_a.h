#ifndef DUNGEON_OVL_BB1054_H
#define DUNGEON_OVL_BB1054_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "dungeon/system/random.h"
struct ObjectNodeHeader;


extern u8 battnel_slot_a_direction_frames[];
extern u8 battnel_slot_a_sleep_direction_frames[];

struct ActorRecord;
struct ActorRecord *spawn_battnel_slot_a(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height);
#endif
