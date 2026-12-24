#ifndef INCLUDE_DUNGEON_MONSTER_MANDARA_SPAWN_API_SLOT_C_H
#define INCLUDE_DUNGEON_MONSTER_MANDARA_SPAWN_API_SLOT_C_H

/* Functions defined in src/dungeon/monster/mandara/spawn_mandara.c. */
#include "common.h"

struct ActorRecord;
struct ActorRecord *spawn_mandara_in_slot_c(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

#endif
