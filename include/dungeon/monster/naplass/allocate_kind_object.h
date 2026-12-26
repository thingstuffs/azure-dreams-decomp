#ifndef DUNGEON_OVL_F8F070_H
#define DUNGEON_OVL_F8F070_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "dungeon/monster/dreamin.h"
#include "dungeon/system/random.h"
struct R03_80170A28_S_80170A28_2;
struct ObjectNodeHeader;


extern void func_8015EA3C(void *entity, struct R03_80170A28_S_80170A28_2 *motion, void *part);

struct ActorRecord *spawn_naplass_slot_f(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_naplass_slot_d(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_naplass_slot_c(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_naplass_slot_a(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
#endif
