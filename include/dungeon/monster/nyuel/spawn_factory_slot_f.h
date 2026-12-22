#ifndef INCLUDE_DUNGEON_MONSTER_NYUEL_SPAWN_FACTORY_SLOT_F_H
#define INCLUDE_DUNGEON_MONSTER_NYUEL_SPAWN_FACTORY_SLOT_F_H

/* Functions defined in src/dungeon/monster/nyuel/spawn_nyuel_slot_f.c. */
#include "modules/dungeon_ovl_bbd094.h"
#include "common.h"

struct ActorRecord;
typedef struct ActorRecord *(*NyuelSpawnCallback)(s16, s16, u16, s16);

struct ActorRecord *spawn_nyuel_slot_f(s16 flags, s16 tile_x, u16 tile_y, s16 spawn_height);

#endif
