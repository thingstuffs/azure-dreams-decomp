#ifndef DUNGEON_LEVEL_MONSTER_SPAWN_H
#define DUNGEON_LEVEL_MONSTER_SPAWN_H

#include "common.h"

/* The first 32 bytes of the floor resource hold sixteen of these pairs. */
typedef struct FloorMonsterSpawn {
    u8 species;
    u8 level;
} FloorMonsterSpawn;

#endif
