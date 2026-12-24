#ifndef INCLUDE_DUNGEON_MONSTER_VIPER_SPAWN_FACTORY_DEFAULT_H
#define INCLUDE_DUNGEON_MONSTER_VIPER_SPAWN_FACTORY_DEFAULT_H

/* Functions defined in src/dungeon/monster/viper/spawn_viper.c. */
#include "common.h"

struct ActorRecord;
struct ActorRecord *spawn_viper(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

#endif
