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
struct R03_80170A28_S_80170A28_2;
struct ObjectNodeHeader;


extern s32 generate_random_value(void);
extern void func_8015EA3C(void *entity, struct R03_80170A28_S_80170A28_2 *motion, void *part);
extern void dispatch_dreamin_actions(ActorRecord *actor_in, ObjectPosition *actor_data_in, SpriteFrameState *sprite_in, ActorRecord *status_in);

void * spawn_naplass(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
#endif
