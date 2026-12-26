#ifndef INCLUDE_DUNGEON_MONSTER_VIPER_SPAWN_FACTORY_DEFAULT_H
#define INCLUDE_DUNGEON_MONSTER_VIPER_SPAWN_FACTORY_DEFAULT_H

/* Functions defined in src/dungeon/monster/viper/spawn_viper.c. */
#include "common.h"

struct ActorRecord;
struct ActorRecord *spawn_viper_slot_g(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_viper_slot_f(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_viper_slot_c(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_viper_slot_a(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

#endif
