#ifndef INCLUDE_DUNGEON_MONSTER_VIPER_SPAWN_FACTORY_DEFAULT_H
#define INCLUDE_DUNGEON_MONSTER_VIPER_SPAWN_FACTORY_DEFAULT_H

/* The Viper spawners of slots A, C, F and G. */
#include "common.h"

struct ActorRecord;
struct ActorRecord *spawn_viper(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

#endif
