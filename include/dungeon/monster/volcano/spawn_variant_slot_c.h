#ifndef INCLUDE_DUNGEON_MONSTER_VOLCANO_SPAWN_VARIANT_SLOT_C_H
#define INCLUDE_DUNGEON_MONSTER_VOLCANO_SPAWN_VARIANT_SLOT_C_H

/* Functions defined in src/dungeon/monster/volcano/spawn_volcano.c. */
#include "modules/dungeon_ovl_e1b054.h"
#include "common.h"

struct ActorRecord;
struct ActorRecord *spawn_volcano_slot_f(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_volcano_slot_d(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_volcano_slot_c(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_volcano_slot_a(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

#endif
