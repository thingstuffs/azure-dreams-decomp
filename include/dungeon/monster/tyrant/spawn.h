#ifndef DUNGEON_MONSTER_TYRANT_SPAWN_H
#define DUNGEON_MONSTER_TYRANT_SPAWN_H

#include "common.h"

struct ActorRecord;
struct ActorRecord *spawn_tyrant_slot_a(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_tyrant_slot_d(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

struct ActorRecord *spawn_tyrant_slot_c(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;


#endif
