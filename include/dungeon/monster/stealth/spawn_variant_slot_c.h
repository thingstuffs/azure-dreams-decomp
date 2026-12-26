#ifndef INCLUDE_DUNGEON_MONSTER_STEALTH_SPAWN_VARIANT_SLOT_C_H
#define INCLUDE_DUNGEON_MONSTER_STEALTH_SPAWN_VARIANT_SLOT_C_H

/* Functions defined in src/dungeon/monster/stealth/spawn_stealth_slot_c.c. */
#include "shared/object_node.h"
#include "common.h"

struct ActorRecord;
struct ActorRecord *spawn_stealth_slot_f(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_stealth_slot_d(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_stealth_slot_c(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height);

#endif
