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


#include "engine/texture.h"
#include "dungeon/system/random.h"


struct ActorRecord *spawn_kraken(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
#endif
