#ifndef DUNGEON_OVL_EF906C_H
#define DUNGEON_OVL_EF906C_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "dungeon/actor/status.h"
#include "engine/node/allocation.h"
struct ObjectNodeHeader;

   /* part_a in func_8014C86C */


   /* elem in func_8014C86C */

extern s32 generate_random_value(void);
#include "engine/texture.h"


void * spawn_kraken(s16 spawn_flags, s16 attr_a, s16 attr_b, s16 attr_c);
#endif
