#ifndef DUNGEON_OVL_F7D070_P01_H
#define DUNGEON_OVL_F7D070_P01_H
#include "dungeon/monster/naplass_frames.h"
#include "dungeon/monster/action_continuations.h"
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
#include "dungeon/system/random.h"
struct ObjectNodeHeader;








struct ActorRecord *allocate_actor_effect_object(s16 kind_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
#endif
